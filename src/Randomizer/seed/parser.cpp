#include <Core/utils/json_serializers.h>
#include <Randomizer/randomizer.h>
#include <Randomizer/seed/archive.h>
#include <Randomizer/seed/parser.h>
#include <magic_enum/magic_enum.hpp>


namespace randomizer::seed {
    namespace {
        bool is_seed_version_supported(const semver::version<>& version) {
            return semver::try_parse_range(">=0.0.0 <=1.0.0").value().contains(version);
        }
    }

    std::variant<SeedMetaData, ParserError> parse_meta_data(const std::shared_ptr<SeedArchive>& archive) {
        SeedMetaData data;

        const auto version_string = archive->get_format_version();
        const auto parsed_version = semver::try_parse(version_string);

        if (!parsed_version.has_value()) {
            return ParserError::WrongVersion;
        }

        data.version = *parsed_version;
        if (!is_seed_version_supported(data.version)) {
            return ParserError::WrongVersion;
        }

        const auto maybe_preload = archive->get_preload();

        try {
            if (!maybe_preload.has_value()) {
                throw std::exception("Seed didn't contain a preload manifest");
            }

            const auto preload = *maybe_preload;

            preload.at("spawn").get_to(data.spawn);

            if (preload.contains("tags")) {
                preload.at("tags").get_to(data.tags);
            }

            if (preload.contains("slug")) {
                preload.at("slug").get_to(data.slug);
            }

            if (preload.contains("description")) {
                preload.at("description").get_to(data.description);
            }

            if (preload.contains("gameDifficulties")) {
                preload.at("gameDifficulties").get_to(data.game_difficulties);
            }
        } catch (const std::exception&) {
            return ParserError::InvalidSeed;
        }

        return data;
    }

    SeedParseOutput parse(const std::shared_ptr<SeedArchive>& archive) {
        std::string current_item;

        SeedParseOutput output;

        try {
            const auto maybe_assembly = archive->get_assembly();

            if (!maybe_assembly.has_value()) {
                throw std::exception("Seed didn't contain assembly");
            }

            const auto assembly = *maybe_assembly;

            const auto meta_data_result = parse_meta_data(archive);

            if (std::holds_alternative<ParserError>(meta_data_result)) {
                throw std::exception(std::format("Failed to parse seed metadata: {}", magic_enum::enum_name(std::get<ParserError>(meta_data_result))).c_str());
            }

            output.meta = std::get<SeedMetaData>(meta_data_result);

            const auto triggers = assembly.at("triggers");

            for (const auto& client_trigger_mapping: triggers.at("client").items()) {
                const auto client_trigger = nlohmann::json(client_trigger_mapping.key()).get<SeedClientTrigger>();
                const auto command_id = client_trigger_mapping.value().get<std::size_t>();

                if (client_trigger == SeedClientTrigger::INVALID) {
                    throw std::exception(std::format("Invalid ClientTrigger: {}", client_trigger_mapping.key()).c_str());
                }

                output.data.client_triggers[client_trigger] = command_id;
            }

            using shape_triggers_t = std::unordered_map<std::string, SeedData::ShapeTriggers::ShapeCommands>;
            for (const auto& [shape_id_string, command_ids]: triggers.at("shape").get<shape_triggers_t>()) {
                output.data.shape_triggers.set_commands(std::stoll(shape_id_string), command_ids);
            }

            using wheel_triggers_t = std::unordered_map<std::string, std::unordered_map<std::string, SeedData::WheelTriggers::WheelItemCommands>>;
            for (const auto& [wheel_id_string, wheel_item_mappings]: triggers.at("wheel").get<wheel_triggers_t>()) {
                for (const auto& [position_string, command_ids] : wheel_item_mappings) {
                    output.data.wheel_triggers.set_commands(
                        std::stoll(wheel_id_string),
                        static_cast<features::wheel::WheelItemPosition>(std::stoll(position_string)),
                        command_ids
                    );
                }
            }

            for (const auto& uber_state_trigger_mapping: triggers.at("uberState")) {
                const auto& trigger = uber_state_trigger_mapping.at(0);

                if (trigger.contains("Condition")) {
                    current_item = "Condition";
                    auto& condition = output.data.uber_state_triggers.emplace_back();
                    condition.trigger = trigger.at("Condition").get<std::size_t>();
                    condition.command_id = uber_state_trigger_mapping.at(1).get<std::size_t>();


                } else if (trigger.contains("Binding")) {
                    current_item = "Binding";
                    auto& condition = output.data.uber_state_triggers.emplace_back();
                    const auto& binding = trigger.at("Binding");
                    const auto state = core::api::uber_states::UntypedUberState(binding.at(0).get<int>(), binding.at(1).get<int>());
                    condition.trigger = state;
                    condition.command_id = uber_state_trigger_mapping.at(1).get<std::size_t>();

                } else {
                    current_item = trigger.begin()->get<std::string>();
                    throw std::exception("Invalid event type");
                }
            }

            for (const auto& command_entry: assembly.at("commandLookup")) {
                auto& command = output.data.commands.emplace_back();
                for (const auto& instruction_entry: command_entry) {
                    current_item = instruction_entry.is_string() ? instruction_entry.get<std::string>() : instruction_entry.begin().key();
                    auto instruction = create_instruction(instruction_entry);
                    if (instruction != nullptr) {
                        command.push_back(std::move(instruction));
                    }
                }
            }
        } catch (const std::exception& e) {
            if (current_item.empty()) {
                output.parser_error = e.what();
            } else {
                output.parser_error = std::format("{}: {}", current_item, e.what());
            }
        }

        return output;
    }
} // namespace randomizer::seed::modern_parser
