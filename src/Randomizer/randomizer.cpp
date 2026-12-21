#include <Core/api/game/debug_menu.h>
#include <Core/api/game/game.h>
#include <Core/api/game/player.h>
#include <Core/api/scenes/scene_load.h>
#include <Core/api/uber_states/uber_state_handlers.h>
#include <Core/core.h>
#include <Core/input/input_lock.h>
#include <Core/settings.h>
#include <Modloader/app/methods/GameController.h>
#include <Modloader/app/methods/SaveSlotsManager.h>
#include <Modloader/fs.h>
#include <Modloader/il2cpp_math.h>
#include <Modloader/modloader.h>
#include <Randomizer/features/wheel.h>
#include <Randomizer/game/pickups/quests.h>
#include <Randomizer/game/shops/shop.h>
#include <Randomizer/randomizer.h>
#include <Randomizer/seed/parser.h>
#include <Randomizer/seed/seed_source.h>
#include <Randomizer/uber_states/uber_state_intercepts.h>
#include <fstream>
#include <utility>

#include "map/reveal_map.h"


namespace randomizer {
    using namespace app::classes;

    namespace {
        seed::Seed randomizer_seed;
        online::NetworkClient network_client_instance;
        online::MultiplayerUniverse multiplayer_universe_instance;
        seedgen_interface::SeedgenService seedgen_service_instance;
        messages::MessageQueue message_queue_instance({0.f, 3.f});
        messages::RecentMessagesView recent_messages_view_instance{};

        auto seed_meta_save_data = std::make_shared<seed::SaveSlotSeedMetaData>();
        auto seed_archive_save_data = std::make_shared<seed::SeedArchiveSaveMetaData>(true);

        std::shared_ptr<seed::SeedSource> new_game_seed_source = std::make_shared<seed::InvalidSeedSource>("empty");
        std::shared_ptr<seed::SeedArchive> new_game_seed_archive; // Set by spawning_and_preloading.cpp

        bool pause_timer = false;

        std::optional<long> multiverse_id_to_connect_to = std::nullopt;

        [[maybe_unused]]
        auto on_before_shutdown = core::api::game::event_bus().on<core::api::game::events::Shutdown>([](auto) {
            server_disconnect();
        });

        std::vector<std::function<void()>> input_unlocked_callbacks;
        [[maybe_unused]]
        auto on_input_locked_handler = core::api::game::event_bus().on<core::api::game::events::FixedUpdate>([](auto) {
            if (!core::api::game::player::can_move()) {
                return;
            }

            for (auto const& callback: input_unlocked_callbacks) {
                callback();
            }

            input_unlocked_callbacks.clear();
        });

        [[maybe_unused]]
        auto on_restored_checkoint = core::api::game::event_bus().on<core::api::game::events::RestoredCheckpoint>([](auto) {
            message_queue().clear_since_last_checkpoint();
        });

        [[maybe_unused]]
        auto on_after_seed_loaded = event_bus().on<events::SeedLoaded>([](auto) {
            seedgen_service().set_seedgen_info(seed_archive_save_data->seed_archive->get_seedgen_info());
            multiplayer_universe_instance.uber_state_handler().clear_unsyncables();
            features::wheel::reset_all_wheels();
        });

        [[maybe_unused]]
        auto on_before_new_game_initialized = core::api::game::event_bus().on<core::api::game::events::BeforeNewGameInitialized>([](auto) {
            pause_timer = true;

            seed_meta_save_data->seed_source_string = new_game_seed_source->to_source_string();
            seed_archive_save_data->seed_archive = new_game_seed_archive;
            randomizer_seed.read(seed_archive_save_data->seed_archive, seed::parse, false);

            // Allow cheats in offline games and clear GUID restrictions
            if (!seed_meta_save_data->get_source()->get_server_connection().has_value()) {
                core::api::game::debug_menu::set_should_prevent_cheats(false);
                multiplayer_universe().set_restrict_to_save_guid(std::nullopt);
            }

            core::api::game::player::shard_slots().set(3);
            game_seed().environment().reset_serialized_values();
            game_seed().environment().reset_volatile_values();
            recent_messages_view().clear_messages();

            core::api::game::player::set_position(
                modloader::math::to_vec3(game_seed().meta().transform([](auto& meta) {
                    return meta.spawn;
                }).value_or(seed::SeedMetaData().spawn)),
                false
            );

            game_seed().fire_client_trigger(seed::SeedClientTrigger::SaveLoaded, true);
            game_seed().fire_client_trigger(seed::SeedClientTrigger::Spawn, true);
        });

        [[maybe_unused]]
        auto on_after_new_game_initialized = core::api::game::event_bus().on<core::api::game::events::AfterNewGameInitialized>([](auto) {
            modloader::info("save_file", std::format("Initialized save file in slot {}", SaveSlotsManager::get_CurrentSlotIndex()));
            pause_timer = false;

            map::filter::current_map_filter().set(map::filter::MapFilter::InLogic);
            map::reveal_entire_map();
            core::api::game::save(true);
            uber_states::disable_reverts() = false;

            if (network_client().wants_connection()) {
                multiplayer_universe().report_player_save_guid(core::save_meta::get_current_save_guid());
            }

            game::pickups::quests::clear_queued_quest_messages_on_next_update();
        });

        [[maybe_unused]]
        auto on_fixed_update = core::api::game::event_bus().on<core::api::game::events::FixedUpdate>([](auto) {
            const float delta_time = core::api::game::fixed_delta_time();

            game_seed().fire_client_trigger(seed::SeedClientTrigger::Tick);
            game_seed().process_timers(delta_time);
        });

        [[maybe_unused]]
        auto on_finished_loading_save_handle = core::api::game::event_bus().on<core::api::game::events::FinishedLoadingSave>(
            [](auto) {
                modloader::info("save_file", std::format("Loaded save file in slot {}", SaveSlotsManager::get_CurrentSlotIndex()));
            }
        );

        [[maybe_unused]]
        auto on_restore_checkpoint = core::api::game::event_bus().on<core::api::game::events::RestoredCheckpoint>([](auto) {
            randomizer_seed.fire_client_trigger(seed::SeedClientTrigger::SaveLoaded);
        });

        [[maybe_unused]]
        auto on_respawned = core::api::game::event_bus().on<core::api::game::events::RespawnedAfterDeath>([](auto) {
            randomizer_seed.fire_client_trigger(seed::SeedClientTrigger::RespawnAfterDeath);
        });

        [[maybe_unused]]
        auto on_game_ready = modloader::event_bus().on<modloader::events::GameReady>([](auto) {
            multiplayer_universe_instance.register_packet_handlers(network_client_instance);

            // TODO: Don't just do this on game ready.
            modloader::cursor_lock(core::settings::lock_cursor());

            seed_meta_save_data = std::make_unique<seed::SaveSlotSeedMetaData>();

            register_slot(SaveMetaSlot::SeedMetaData, SaveMetaSlotPersistence::ThroughDeathsAndQTMsAndBackups, seed_meta_save_data);
            register_slot(SaveMetaSlot::SeedArchiveData, SaveMetaSlotPersistence::ThroughDeathsAndQTMsAndBackups, seed_archive_save_data);
            register_slot(SaveMetaSlot::Shops, SaveMetaSlotPersistence::None, game::shops::shops());

            load_new_game_source();
        });

        IL2CPP_INTERCEPT(void, GameController, ParseCommandLineArgs, app::GameController * this_ptr) {
            next::GameController::ParseCommandLineArgs(this_ptr);
            core::api::game::debug_menu::set_debug_enabled(core::settings::debug_controls());
        }

        auto on_modloader_injection_complete = modloader::event_bus().on<modloader::events::InjectionComplete>([](auto) {
            core::api::graphics::textures::register_source("Bundle", [](const std::string& path) -> std::optional<app::Texture*> {
                if (seed_archive_save_data->seed_archive == nullptr) {
                    return std::nullopt;
                }

                return seed_archive_save_data->seed_archive->get_asset_texture(path).transform([](auto texture_2d) { return reinterpret_cast<app::Texture*>(texture_2d); });
            });
        });
    } // namespace

    bool timer_should_pause() {
        return pause_timer;
    }

    void load_new_game_source() {
        std::ifstream seed_source_file(modloader::fs::get_client_user_data_path(".newgameseedsource"), std::ios::binary);

        if (seed_source_file.is_open()) {
            std::string source_str;
            std::getline(seed_source_file, source_str);

            trim(source_str);

            new_game_seed_source = seed::parse_source_string(source_str);
            event_bus().emit(events::NewGameSeedSourceUpdated());
        }
    }

    semver::version<> randomizer_version() {
        semver::version version = semver::from_string("0.0.0");
        const std::ifstream version_file(modloader::get_install_data_path("versions/randomizer_version"));
        if (version_file.is_open()) {
            std::stringstream version_buffer;
            version_buffer << version_file.rdbuf();
            const auto parsed = semver::try_parse(trim_copy(version_buffer.str()));

            if (parsed.has_value()) {
                version = parsed.value();
            }
        }

        return version;
    }

    void queue_input_unlocked_callback(std::function<void()> const& callback) { input_unlocked_callbacks.push_back(callback); }

    void reread_seed_source() {
        if (!core::api::scenes::is_in_game()) {
            message_queue().enqueue({
               .text = core::Property<std::string>("Enter a save file to reload its seed."),
            }, true);
            return;
        }

        const auto current_source = seed_meta_save_data->get_source();

        if (!current_source->allows_rereading()) {
            message_queue().enqueue({
               .text = core::Property<std::string>("Cannot re-read this seed."),
            }, true);
            return;
        }

        const auto [status, seed_archive] = current_source->poll();

        switch (status) {
            case seed::SourceStatus::Ready:
                seed_archive_save_data->seed_archive = *seed_archive;
                randomizer_seed.read(seed_archive_save_data->seed_archive, seed::parse, true);
                game_seed().fire_client_trigger(seed::SeedClientTrigger::SeedChanged, true);
                break;
            case seed::SourceStatus::Loading:
                message_queue().enqueue({
                    .text = core::Property<std::string>("The seed source is still loading. Please try again later..."),
                }, true);
                break;
            case seed::SourceStatus::Error:
                message_queue().enqueue({
                   .text = core::Property<std::string>(std::format("Error reading seed source: {}", current_source->get_error().value())),
                }, true);
                break;
        }
    }

    void server_reconnect_current_multiverse() {
        if (!multiverse_id_to_connect_to.has_value()) {
            if (network_client().wants_connection()) {
                server_disconnect();
            }

            return;
        }

        server_connect(*multiverse_id_to_connect_to, true);
    }

    void server_connect(long multiverse_id, bool force_reconnect) {
        // Don't try to connect if we are already connected to the target multiverse
        if (
            !force_reconnect &&
            network_client().wants_connection() &&
            multiverse_id_to_connect_to.has_value() &&
            *multiverse_id_to_connect_to == multiverse_id
            ) {
            return;
        }

        if (network_client().wants_connection()) {
            server_disconnect();
        }

        const auto tls = core::settings::server_tls();
        const auto host = core::settings::server_host();
        multiverse_id_to_connect_to = multiverse_id;

        const auto path = std::format("/api/client-websocket/{}/wotw", multiverse_id);
        network_client_instance.websocket_connect(host, tls, path);
    }

    void server_disconnect() {
        network_client_instance.disconnect();
        multiverse_id_to_connect_to = std::nullopt;
        seed::set_server_seed_archive(std::nullopt);
    }

    events::bus_t& event_bus() {
        static events::bus_t bus;
        return bus;
    }

    seed::Seed& game_seed() { return randomizer_seed; }

    online::NetworkClient& network_client() { return network_client_instance; }
    online::MultiplayerUniverse& multiplayer_universe() { return multiplayer_universe_instance; }
    seedgen_interface::SeedgenService& seedgen_service() { return seedgen_service_instance; }
    messages::MessageQueue& message_queue() { return message_queue_instance; }
    messages::RecentMessagesView& recent_messages_view() { return recent_messages_view_instance; }

    std::shared_ptr<seed::SeedSource> get_new_game_seed_source() { return new_game_seed_source; }

    void set_new_game_seed_archive(const std::shared_ptr<seed::SeedArchive>& archive) { new_game_seed_archive = archive; }
    std::optional<long> get_multiverse_id() { return multiverse_id_to_connect_to; }
} // namespace randomizer
