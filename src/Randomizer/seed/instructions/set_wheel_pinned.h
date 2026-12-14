#pragma once
#include <Randomizer/features/wheel.h>
#include <Randomizer/seed/instruction_utils.h>
#include <Randomizer/seed/seed.h>

INSTRUCTION(SetWheelPinned)
    SetWheelPinned(const int wheel) :
        wheel(wheel) {}

    int wheel;

    void execute(Seed& seed, memory::SeedMemory& memory, SeedExecutionEnvironment& environment) override {
        features::wheel::add_or_modify_wheel_from_seed(wheel, [&](auto& wheel) {
            wheel.pinned = memory.heap.get<bool>(0);
        });
    }

    [[nodiscard]] std::string to_string(const Seed& seed, const memory::SeedMemory& memory) override {
        return std::format("SetWheelPinned -> Wheel {} = {}", wheel, memory.heap.get<bool>(0) ? "true" : "false");
    }

    static std::unique_ptr<IInstruction> from_json(const nlohmann::json& j) {
        return std::make_unique<SetWheelPinned>(j.get<int>());
    }
};
