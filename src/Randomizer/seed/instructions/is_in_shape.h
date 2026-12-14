#pragma once
#include <Randomizer/seed/instruction_utils.h>
#include <Randomizer/seed/seed.h>

INSTRUCTION(IsInShape)
    explicit IsInShape(std::size_t id) :
                id(id) {}

    std::size_t id;

    void execute(Seed& seed, memory::SeedMemory& memory, SeedExecutionEnvironment& environment) override {
        memory.heap.set(
            0,
            environment.get_shape(id)
                .transform([](auto&& trigger) { return trigger.get().is_inside(modloader::math::to_vec2(core::api::game::player::get_position())); })
                .value_or(false)
        );
    }

    [[nodiscard]] std::string to_string(const Seed& seed, const memory::SeedMemory& memory) override {
        return std::format("IsInShape -> id = {}", id);
    }

    static std::unique_ptr<IInstruction> from_json(const nlohmann::json& j) {
        return std::make_unique<IsInShape>(
            j.get<std::size_t>()
        );
    }
};
