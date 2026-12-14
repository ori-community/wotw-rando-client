#pragma once

#include <Core/property.h>
#include <Core/save_meta/save_meta.h>
#include <Modloader/app/structs/GameController_GameDifficultyModes__Enum.h>
#include <Randomizer/features/wheel.h>
#include <Randomizer/seed/archive.h>
#include <Randomizer/seed/client_trigger.h>
#include <Randomizer/seed/instructions.h>
#include <Randomizer/seed/seed_source.h>
#include <nlohmann/json.hpp>
#include <semver.hpp>
#include <unordered_map>


namespace randomizer::seed {
    struct SeedData {
        using command_t = std::vector<std::unique_ptr<IInstruction>>;
        struct UberStateTrigger {
            /**
             * command_id = command ID to be executed, command returns whether a condition is satisfied, triggers when that changes from false to true.
             * UberState = trigger every time that uber state changes
             */
            std::variant<std::size_t, core::api::uber_states::UntypedUberState> trigger;
            bool previous_value = false;
            std::size_t command_id = 0;
            core::reactivity::ReactiveEffect::ptr_t reactive_effect;
        };

        struct ShapeTriggers {
            struct ShapeCommands {
                std::optional<std::size_t> enter = std::nullopt;
                std::optional<std::size_t> leave = std::nullopt;

                NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(ShapeCommands, enter, leave);
            };

            std::optional<std::size_t> get_enter_command_id(std::size_t shape_id) const;
            std::optional<std::size_t> get_leave_command_id(std::size_t shape_id) const;

            void set_commands(std::size_t shape_id, const ShapeCommands& command_ids);

        private:
            std::unordered_map<std::size_t, ShapeCommands> commands_by_shape_id;
        };

        struct WheelTriggers {
            struct WheelItemCommands {
                std::optional<std::size_t> ability_1 = std::nullopt;
                std::optional<std::size_t> ability_2 = std::nullopt;
                std::optional<std::size_t> ability_3 = std::nullopt;

                // TODO: Replace with NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT_WITH_NAMES once 3.13.0 is released
                template<typename BasicJsonType, nlohmann::detail::enable_if_t<nlohmann::detail::is_basic_json<BasicJsonType>::value, int> = 0>
                friend void from_json(const BasicJsonType& nlohmann_json_j, WheelItemCommands& nlohmann_json_t) {
                    constexpr WheelItemCommands nlohmann_json_default_obj{};
                    nlohmann_json_t.ability_1 = !nlohmann_json_j.is_null() ? nlohmann_json_j.value("ability1", nlohmann_json_default_obj.ability_1)
                                                                           : nlohmann_json_default_obj.ability_1;
                    nlohmann_json_t.ability_2 = !nlohmann_json_j.is_null() ? nlohmann_json_j.value("ability2", nlohmann_json_default_obj.ability_2)
                                                                           : nlohmann_json_default_obj.ability_2;
                    nlohmann_json_t.ability_3 = !nlohmann_json_j.is_null() ? nlohmann_json_j.value("ability3", nlohmann_json_default_obj.ability_3)
                                                                           : nlohmann_json_default_obj.ability_3;
                };
            };

            std::optional<std::size_t> get_ability_1_command_id(std::size_t wheel_id, features::wheel::WheelItemPosition item_position) const;
            std::optional<std::size_t> get_ability_2_command_id(std::size_t wheel_id, features::wheel::WheelItemPosition item_position) const;
            std::optional<std::size_t> get_ability_3_command_id(std::size_t wheel_id, features::wheel::WheelItemPosition item_position) const;

            void set_commands(std::size_t wheel_id, features::wheel::WheelItemPosition item_position, const WheelItemCommands& command_ids);

        private:
            // (wheel ID, wheel item position) -> WheelItemCommands
            std::unordered_map<std::tuple<std::size_t, features::wheel::WheelItemPosition>, WheelItemCommands> commands_by_wheel_item;
        };

        std::vector<UberStateTrigger> uber_state_triggers{};
        std::unordered_map<SeedClientTrigger, int> client_triggers{};
        ShapeTriggers shape_triggers;
        WheelTriggers wheel_triggers;

        std::vector<command_t> commands{};
    };

    struct GameDifficultySetting {
        bool visible = true;
        std::optional<std::string> label = std::nullopt;
        std::optional<std::string> confirmation_message = std::nullopt;

        // TODO: Replace with NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT_WITH_NAMES once 3.13.0 is released
        template<typename BasicJsonType, nlohmann::detail::enable_if_t<nlohmann::detail::is_basic_json<BasicJsonType>::value, int> = 0>
        friend void to_json(BasicJsonType& nlohmann_json_j, const GameDifficultySetting& nlohmann_json_t) {
            nlohmann_json_j["visible"] = nlohmann_json_t.visible;
            nlohmann_json_j["label"] = nlohmann_json_t.label;
            nlohmann_json_j["confirmationMessage"] = nlohmann_json_t.confirmation_message;
        }

        template<typename BasicJsonType, nlohmann::detail::enable_if_t<nlohmann::detail::is_basic_json<BasicJsonType>::value, int> = 0>
        friend void from_json(const BasicJsonType& nlohmann_json_j, GameDifficultySetting& nlohmann_json_t) {
            const GameDifficultySetting nlohmann_json_default_obj{};
            nlohmann_json_t.visible = !nlohmann_json_j.is_null() ? nlohmann_json_j.value("visible", nlohmann_json_default_obj.visible)
                                                                 : nlohmann_json_default_obj.visible;
            nlohmann_json_t.label = !nlohmann_json_j.is_null() ? nlohmann_json_j.value("label", nlohmann_json_default_obj.label)
                                                               : nlohmann_json_default_obj.label;
            nlohmann_json_t.confirmation_message = !nlohmann_json_j.is_null()
                ? nlohmann_json_j.value("confirmationMessage", nlohmann_json_default_obj.confirmation_message)
                : nlohmann_json_default_obj.confirmation_message;
        }
    };

    struct GameDifficultySettings {
        GameDifficultySetting easy = GameDifficultySetting();
        GameDifficultySetting normal = GameDifficultySetting();
        GameDifficultySetting hard = GameDifficultySetting();

        NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(
            GameDifficultySettings,
            easy,
            normal,
            hard
        )

        GameDifficultySetting get_for_game_difficulty(app::GameController_GameDifficultyModes__Enum difficulty) const {
            switch (difficulty) {
                case app::GameController_GameDifficultyModes__Enum::Easy:
                    return easy;
                case app::GameController_GameDifficultyModes__Enum::Normal:
                    return normal;
                case app::GameController_GameDifficultyModes__Enum::Hard:
                    return hard;
            }

            throw std::exception("Invalid difficulty given");
        }

        /**
         * @return The first intended difficulty in order: Normal, Easy, Hard
         */
        std::optional<app::GameController_GameDifficultyModes__Enum> get_first_visible_difficulty() const {
            if (normal.visible) {
                return app::GameController_GameDifficultyModes__Enum::Normal;
            }

            if (easy.visible) {
                return app::GameController_GameDifficultyModes__Enum::Easy;
            }

            if (hard.visible) {
                return app::GameController_GameDifficultyModes__Enum::Hard;
            }

            return std::nullopt;
        }
    };

    struct SeedMetaData {
        semver::version<> version = semver::version(0, 0, 0);
        std::vector<std::string> tags;
        app::Vector2 spawn = {-798.797058f, -4310.119141f};
        std::optional<std::string> slug;
        std::optional<std::string> description;
        GameDifficultySettings game_difficulties;
    };

    struct SeedParseOutput {
        std::optional<std::string> parser_error;
        SeedMetaData meta;
        SeedData data;
    };

    class Seed {
    public:
        struct Timer {
            core::api::uber_states::UntypedUberState toggle;
            core::api::uber_states::UntypedUberState value;
        };

        using seed_parser_fn_t = std::function<SeedParseOutput(const std::shared_ptr<SeedArchive>& seed_archive)>;

        Seed();

        void read(const std::shared_ptr<SeedArchive>& seed_archive, const seed_parser_fn_t& parser, bool show_message = true);
        void show_tags_message(const std::string& prepend = "") const;

        bool should_grant() const;

        /**
         * Fires a client trigger
         * @param event The client trigger to fire
         * @param force_outside_game True if this client event should be executed even when not in game (e.g. main menu or during initialization)
         */
        void fire_client_trigger(SeedClientTrigger event, bool force_outside_game = false);

        void prevent_grants(const std::function<bool()>& callback) { m_prevent_grant_callbacks.push_back(callback); }
        void execute_command(std::size_t id);

        const SeedData::ShapeTriggers& shape_triggers() const;
        const SeedData::WheelTriggers& wheel_triggers() const;
        const std::optional<SeedMetaData>& meta() const;

        const memory::SeedMemory& memory() const { return m_memory; }
        SeedExecutionEnvironment& environment() { return *m_environment; }

        void process_timers(float delta_time);

        /** Returns true if a seed has been successfully loaded (= seed metadata exists)  */
        bool is_loaded();

    private:
        static constexpr unsigned int MAX_COMMAND_STACK_SIZE = 256;

        std::shared_ptr<SeedArchive> m_seed_archive = nullptr;
        std::optional<SeedMetaData> m_meta;
        SeedData m_data;

        std::vector<std::function<bool()>> m_prevent_grant_callbacks;
        std::vector<Timer> m_timers;
        std::shared_ptr<SeedExecutionEnvironment> m_environment = std::make_shared<SeedExecutionEnvironment>(*this);

        bool m_is_reading_seed = false;
        bool m_force_grant_outside_game = false;
        unsigned int m_command_stack_size = 0;
        memory::SeedMemory m_memory{};
    };


    class SaveSlotSeedMetaData final : public core::save_meta::CborSaveMetaSerializable {
    public:
        /** The seed source string that was used when this save file was created. (see parse_source_string) */
        std::string seed_source_string;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(
            SaveSlotSeedMetaData,
            seed_source_string
        );

        nlohmann::json json_serialize() override;
        void json_deserialize(nlohmann::json& j) override;

        std::shared_ptr<SeedSource> get_source() const;
    };

    class SeedArchiveSaveMetaData final : public core::save_meta::SaveMetaHandler {
    public:
        explicit SeedArchiveSaveMetaData(const bool m_load_seed_when_slot_loaded) :
            m_load_seed_when_slot_loaded(m_load_seed_when_slot_loaded) {}

        std::shared_ptr<SeedArchive> seed_archive;

        std::vector<std::byte> save() override;
        void load(core::utils::ConstByteStream& stream) override;

    private:
        bool m_load_seed_when_slot_loaded = false;
    };
} // namespace randomizer::seed
