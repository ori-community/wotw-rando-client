#pragma once

#include <nlohmann/json.hpp>

namespace randomizer::seed {
    enum class SeedClientTrigger {
        INVALID,
        /// When Action::Binding1 is invoked
        Binding1,
        /// When Action::Binding2 is invoked
        Binding2,
        /// When Action::Binding3 is invoked
        Binding3,
        /// When Action::Binding4 is invoked
        Binding4,
        /// When Action::Binding5 is invoked
        Binding5,
        /// When Action::ShowProgressWithHints is invoked
        ProgressMessage,
        /// Every frame
        Tick,
        /// When a new save is initialized, just before the spawn save is made.
        Spawn,
        /// Whenever the game loads a save state. This happens for example after dying, when loading a
        /// save from the main menu or when voiding out.
        SaveLoaded,
        /// Helper for initializing static (i.e. non-serialized) data that triggers on spawn and when
        /// the seed was reread.
        Initialize,
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(
        SeedClientTrigger,
        {
            {SeedClientTrigger::INVALID,                    "INVALID"                   },
            {SeedClientTrigger::Binding1,                   "Binding1"                  },
            {SeedClientTrigger::Binding2,                   "Binding2"                  },
            {SeedClientTrigger::Binding3,                   "Binding3"                  },
            {SeedClientTrigger::Binding4,                   "Binding4"                  },
            {SeedClientTrigger::Binding5,                   "Binding5"                  },
            {SeedClientTrigger::ProgressMessage,            "ProgressMessage"           },
            {SeedClientTrigger::Tick,                       "Tick"                      },
            {SeedClientTrigger::Spawn,                      "Spawn"                     },
            {SeedClientTrigger::SaveLoaded,                 "SaveLoaded"                },
            {SeedClientTrigger::Initialize,                 "Initialize"                },
        }
    );
} // namespace randomizer::seed
