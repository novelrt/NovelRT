#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/IEcsSystem.hpp>

#include <NovelRT/Ecs/Scripting/DecisionTreeStepSystem.hpp>

#include <memory>

namespace NovelRT::Scripting
{
    class DecisionTreeCue;
}

namespace NovelRT::Ecs::Scripting
{
    class TriggerCueStepSystem final : public NovelRT::Ecs::Scripting::DecisionTreeStepSystem
    {
    public:
        TriggerCueStepSystem(DecisionTreeStateManager&, SystemScheduler&);
        ~TriggerCueStepSystem() override = default;

        void Update(Timing::Timestamp, Timing::Timestamp::duration, Catalogue catalogue) override;
    };
}
