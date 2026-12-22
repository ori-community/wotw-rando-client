#pragma once
#include <Randomizer/seed/instruction_utils.h>
#include <Randomizer/seed/seed.h>

INSTRUCTION(ServerSyncDisable)
    explicit ServerSyncDisable(const int group, const int member) :
        group(group),
        member(member) {}

    int group;
    int member;

    void execute(Seed& seed, memory::SeedMemory& memory, SeedExecutionEnvironment& environment) override {
        const core::api::uber_states::UntypedUberId state_id(group, member);
        environment.set_sync_disabled(state_id);
    }

    [[nodiscard]] std::string to_string(const Seed& seed, const memory::SeedMemory& memory) override {
        return std::format("ServerSyncDisable -> {}|{}", group, member);
    }

    static std::unique_ptr<IInstruction> from_json(const nlohmann::json& j) {
        return std::make_unique<ServerSyncDisable>(j.at(0).get<int>(), j.at(1).get<int>());
    }
};
