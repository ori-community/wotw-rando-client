#include <Common/vx.h>
#include <Core/api/game/game.h>
#include <Core/core.h>
#include <Profiler/tracy.h>
#include <Randomizer/game/shops/shop.h>
#include <Randomizer/randomizer.h>
#include <Randomizer/seed/parser.h>
#include <Randomizer/seed/seed.h>


namespace randomizer::seed {
    std::optional<std::size_t> SeedData::ShapeTriggers::get_enter_command_id(std::size_t shape_id) const {
        const auto it = commands_by_shape_id.find(shape_id);
        if (it != commands_by_shape_id.end() && it->second.leave.has_value()) {
            return *it->second.leave;
        }
        return std::nullopt;
    }

    std::optional<std::size_t> SeedData::ShapeTriggers::get_leave_command_id(std::size_t shape_id) const {
        const auto it = commands_by_shape_id.find(shape_id);
        if (it != commands_by_shape_id.end() && it->second.leave.has_value()) {
            return *it->second.leave;
        }
        return std::nullopt;
    }

    void SeedData::ShapeTriggers::set_commands(std::size_t shape_id, const ShapeCommands& command_ids) {
        commands_by_shape_id[shape_id] = command_ids;
    }

    std::optional<std::size_t> SeedData::WheelTriggers::get_ability_1_command_id(std::size_t wheel_id, features::wheel::WheelItemPosition item_position) const {
        const auto it = commands_by_wheel_item.find({wheel_id, item_position});
        if (it != commands_by_wheel_item.end() && it->second.ability_1.has_value()) {
            return *it->second.ability_1;
        }
        return std::nullopt;
    }

    std::optional<std::size_t> SeedData::WheelTriggers::get_ability_2_command_id(std::size_t wheel_id, features::wheel::WheelItemPosition item_position) const {
        const auto it = commands_by_wheel_item.find({wheel_id, item_position});
        if (it != commands_by_wheel_item.end() && it->second.ability_2.has_value()) {
            return *it->second.ability_2;
        }
        return std::nullopt;
    }

    std::optional<std::size_t> SeedData::WheelTriggers::get_ability_3_command_id(std::size_t wheel_id, features::wheel::WheelItemPosition item_position) const {
        const auto it = commands_by_wheel_item.find({wheel_id, item_position});
        if (it != commands_by_wheel_item.end() && it->second.ability_3.has_value()) {
            return *it->second.ability_3;
        }
        return std::nullopt;
    }

    void SeedData::WheelTriggers::set_commands(std::size_t wheel_id, features::wheel::WheelItemPosition item_position, const WheelItemCommands& command_ids) {
        commands_by_wheel_item[{wheel_id, item_position}] = command_ids;
    }

    Seed::Seed() {
        register_slot(SaveMetaSlot::SeedEnvironment, SaveMetaSlotPersistence::None, m_environment);
    }

    void Seed::read(const std::shared_ptr<SeedArchive>& seed_archive, const seed_parser_fn_t& parser, const bool show_message) {
        {
            m_seed_archive = seed_archive;
            m_memory.clear();

            m_environment->reset_volatile_values();
            auto [parser_error, meta, data] = parser(m_seed_archive);

            if (parser_error.has_value()) {
                std::string error_message = "Failed to load seed:\n";
                error_message += *parser_error;

                modloader::error("seed", error_message);
                message_queue().enqueue({
                    .text = core::Property(error_message),
                    .time_left = 6.f,
                }, true);

                m_meta = std::nullopt;
                m_data = SeedData();
                return;
            }

            m_meta = std::move(meta);
            m_data = std::move(data);
        }

        // clang-format off
        {
            common::ScopedSetter _(m_is_reading_seed, true);

            for (auto& condition: m_data.uber_state_triggers) {
                condition.trigger | vx::match {
                    [&](const int& condition_command_id) {
                        auto builder = core::reactivity::watch_effect()
                            .effect([=, this] {
                                execute_command(condition_command_id);
                            });

                        condition.reactive_effect = builder.after([&] {
                            const auto new_value = m_memory.heap.get<bool>(0);
                            const auto condition_changed = condition.previous_value != new_value;

                            if (condition_changed) {
                                condition.previous_value = new_value;
                            }

                            // When the condition did not change, or we should not grant, don't execute.
                            // On load, we only want to update condition.previous_value so don't execute either.
                            if (!should_grant() || !condition_changed || core::reactivity::is_effect_running_because_of_trigger_on_load()) {
                                return;
                            }

                            if (new_value) {
                                core::reactivity::run_after_effects([&] {
                                    execute_command(condition.command_id);
                                });
                            }
                        })
                        .trigger_on_load()  // This is to reset condition.previous_value
                        .finalize();
                    },
                    [&](const core::api::uber_states::UntypedUberState& uber_state) {
                        const auto builder = core::reactivity::watch_effect()
                            .effect({uber_state});

                        condition.reactive_effect = builder.after([&] {
                            if (!should_grant()) {
                                return;
                            }

                            core::reactivity::run_after_effects([&] {
                                execute_command(condition.command_id);
                            });
                        }).finalize();
                    },
                };
            }
        }
        // clang-format on

        event_bus().emit(events::SeedLoaded());

        if (!show_message) {
            return;
        }

        show_tags_message("Reloaded seed.");
    }

    void Seed::show_tags_message(const std::string& prepend) const {
        if (!m_meta.has_value()) {
            message_queue().enqueue({
                .text = core::Property<std::string>("No seed loaded"),
                .time_left = 3.f,
            }, true);
            return;
        }

        std::string message = prepend;

        if (m_meta->slug.has_value()) {
            if (!message.empty()) {
                message += "\n";
            }
            message += std::format("Slug: <hex_9ee2f7ff>{}</>", *m_meta->slug);
        }

        if (!m_meta->tags.empty()) {
            if (!message.empty()) {
                message += "\n";
            }

            std::string tags_string = "Tags: ";
            tags_string += m_meta->tags | std::views::join_with(std::string_view(", ")) | std::ranges::to<std::string>();
            message += "<s_0.75><ls_0.8>" + tags_string + "</></>";
        }

        message_queue().enqueue({
            .text = core::Property(message),
            .time_left = 5.f,
        }, true);
    }

    void Seed::execute_command(const std::size_t id) {
        if (m_data.commands.size() <= id) {
            throw std::exception(std::format("Command ID {} out of bounds", id).c_str());
        }

        if (m_command_stack_size > MAX_COMMAND_STACK_SIZE) {
            const auto error_message = std::format(
                "Exceeded maximum command stack size of {} while trying\nto execute command ID {}. Use profiler to debug.",
                MAX_COMMAND_STACK_SIZE,
                id
            );

            message_queue().enqueue({
                .text = core::Property(error_message),
                .time_left = 5.f,
            }, true);

            modloader::error("instructions", error_message);
            return;
        }

        ++m_command_stack_size;
        const auto _queued_message_pickup_position_scope = m_environment->scope_queued_message_pickup_position();

        for (const auto& command: m_data.commands.at(id)) {
            try {
                ZoneScopedN("Instruction");

#ifdef ENABLE_PROFILER
                const auto command_text = command->to_string(*this, m_memory);
                ZoneText(command_text.c_str(), command_text.size());
#endif

                command->execute(*this, m_memory, *m_environment);
            } catch (InstructionError& e) {
                modloader::error(
                    "instructions", std::format("Stopped instruction execution due to error in instruction {}: {}", command->get_name(), e.what())
                );
                break;
            }
        }

        --m_command_stack_size;
    }

    const SeedData::ShapeTriggers& Seed::shape_triggers() const { return m_data.shape_triggers; }
    const SeedData::WheelTriggers& Seed::wheel_triggers() const { return m_data.wheel_triggers; }
    const std::optional<SeedMetaData>& Seed::meta() const { return m_meta; }

    void Seed::fire_client_trigger(const SeedClientTrigger event, bool force_outside_game) {
        if (!m_data.client_triggers.contains(event)) {
            // Reduce spam on seed debugger.
            return;
        }

        common::ScopedSetter _(m_force_grant_outside_game, force_outside_game, common::ScopedSetter<bool>::OP_OR);

        if (!should_grant()) {
            return;
        }

        execute_command(m_data.client_triggers.at(event));

        if (
            event == SeedClientTrigger::Spawn ||
            event == SeedClientTrigger::SaveLoaded ||
            event == SeedClientTrigger::SeedChanged
        ) {
            fire_client_trigger(SeedClientTrigger::Initialize, force_outside_game);
        }
    }

    bool Seed::should_grant() const {
        ZoneScopedN("should_grant");
        return (m_force_grant_outside_game || core::api::game::in_game()) && !m_is_reading_seed &&
            std::ranges::all_of(m_prevent_grant_callbacks, [](const auto& callback) { return !callback(); });
    }

    void Seed::process_timers(const float delta_time) {
        for (auto& timer: m_timers) {
            if (timer.toggle.get<bool>()) {
                timer.value.set(timer.value.get<double>() + delta_time);
            }
        }
    }

    bool Seed::is_loaded() {
        return m_meta.has_value();
    }

    nlohmann::json SaveSlotSeedMetaData::json_serialize() { return *this; }

    void SaveSlotSeedMetaData::json_deserialize(nlohmann::json& j) { j.get_to(*this); }

    std::shared_ptr<SeedSource> SaveSlotSeedMetaData::get_source() const { return seed::parse_source_string(seed_source_string); }

    std::vector<std::byte> SeedArchiveSaveMetaData::save() { return seed_archive != nullptr ? seed_archive->get_archive_data() : std::vector<std::byte>{}; }

    void SeedArchiveSaveMetaData::load(core::utils::ConstByteStream& stream) {
        seed_archive = std::make_shared<SeedArchive>(stream.buffer);

        if (m_load_seed_when_slot_loaded) {
            game_seed().read(seed_archive, seed::parse, false);
        }
    }
} // namespace randomizer::seed
