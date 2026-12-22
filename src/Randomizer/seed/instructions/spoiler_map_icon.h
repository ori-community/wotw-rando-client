#pragma once
#include <Randomizer/seed/instruction_utils.h>
#include <Randomizer/seed/seed.h>
#include <Randomizer/map/map_icons.h>

INSTRUCTION(SpoilerMapIcon)
    explicit SpoilerMapIcon(const std::size_t id, const map::icons::MapIcon::Type icon) :
        id(id),
        icon_type(icon) {}

    std::size_t id;
    map::icons::MapIcon::Type icon_type;

    static map::icons::MapIcon::ptr_t create_spoiler_map_icon(const app::Vector2& world_position, map::icons::MapIcon::Type type, const std::string& label) {
        static map::icons::MapIcon::visibility_effect_fn_t spoiler_icon_visibility_effect_fn = [] (const map::filter::MapFilter& filter) {
            return filter == map::filter::MapFilter::Spoiler
                ? map::icons::MapIcon::Visibilities::visible
                : map::icons::MapIcon::Visibilities::invisible;
        };

        const auto map_icon = std::make_shared<map::icons::MapIcon>(
            type,
            label,
            world_position,
            spoiler_icon_visibility_effect_fn
        );

        map_icon->label_color.set(app::Color{1.0, 1.0, 1.0, 1.0});

        return map_icon;
    }

    void execute(Seed& seed, memory::SeedMemory& memory, SeedExecutionEnvironment& environment) override {
        environment.set_spoiler_map_icon(
            id,
            create_spoiler_map_icon(
                app::Vector2{memory.heap.get<float>(0), memory.heap.get<float>(1)},
                icon_type,
                memory.heap.get<std::string>(0)
            )
        );
    }

    [[nodiscard]] std::string to_string(const Seed& seed, const memory::SeedMemory& memory) override {
        return std::format("SpoilerMapIcon -> {}, {} at {}, {}", id, magic_enum::enum_name(icon_type), memory.heap.get<float>(0), memory.heap.get<float>(1));
    }

    static std::unique_ptr<IInstruction> from_json(const nlohmann::json& j) {
        return std::make_unique<SpoilerMapIcon>(j.at(0).get<int>(), parse_enum<map::icons::MapIcon::Type>(j.at(1)));
    }
};
