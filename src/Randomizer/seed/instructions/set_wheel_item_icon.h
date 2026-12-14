#pragma once
#include <Randomizer/features/wheel.h>
#include <Randomizer/seed/instruction_utils.h>
#include <Randomizer/seed/seed.h>

INSTRUCTION(SetWheelItemIcon)
    SetWheelItemIcon(const int wheel, const features::wheel::WheelItemPosition position, core::api::graphics::textures::TextureIdentifier icon) :
        wheel(wheel),
        position(position),
        icon(std::move(icon)) {}

    int wheel;
    features::wheel::WheelItemPosition position;
    core::api::graphics::textures::TextureIdentifier icon;

    void execute(Seed& seed, memory::SeedMemory& memory, SeedExecutionEnvironment& environment) override {
        features::wheel::add_or_modify_wheel_item_from_seed(wheel, position, [&](auto& item) {
            item.set_texture(icon);
        });
    }

    [[nodiscard]] std::string to_string(const Seed& seed, const memory::SeedMemory& memory) override {
        return std::format("SetWheelItemIcon -> Wheel {}, Position {} = {}:{}", wheel, static_cast<int>(position), icon.protocol, icon.id);
    }

    static std::unique_ptr<IInstruction> from_json(const nlohmann::json& j) {
        return std::make_unique<SetWheelItemIcon>(j.at(0).get<int>(), parse_enum<features::wheel::WheelItemPosition>(j.at(1)), get_texture_identifier_from_json(j.at(2)));
    }
};
