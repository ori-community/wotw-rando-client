#pragma once
#include <Randomizer/seed/instruction_utils.h>
#include <Randomizer/seed/seed.h>

INSTRUCTION(MessageFreePosition)
    explicit MessageFreePosition(const std::size_t id) :
        id(id) {}

    std::size_t id;

    void execute(Seed& seed, memory::SeedMemory& memory, SeedExecutionEnvironment& environment) override {
        environment.modify_free_message_box(id, [&](auto& free_message_box) {
            free_message_box.message_box->position().set(memory.heap.get<float>(0), memory.heap.get<float>(1), 0.f);
        });
    }

    [[nodiscard]] std::string to_string(const Seed& seed, const memory::SeedMemory& memory) override {
        return std::format("MessageFreePosition {} -> {:.3}, {:.3}", id, memory.heap.get<float>(0), memory.heap.get<float>(1));
    }

    static std::unique_ptr<IInstruction> from_json(const nlohmann::json& j) {
        return std::make_unique<MessageFreePosition>(j.get<std::size_t>());
    }
};
