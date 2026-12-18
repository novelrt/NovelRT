#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/IEcsSystem.hpp>

#include <memory>

namespace NovelRT::Scripting
{
    class DecisionTreeStatus;
}

namespace NovelRT::Ecs::Scripting
{
    class DecisionTreeStateManager;

    class DecisionTreeStepSystem : public NovelRT::Ecs::IEcsSystem
    {
    private:
        DecisionTreeStateManager& _stepManager;

    protected:
        DecisionTreeStepSystem(DecisionTreeStateManager&);

        void Continue(Catalogue& catalogue,
                      EntityHandle entity,
                      std::unique_ptr<NovelRT::Scripting::DecisionTreeStatus>&& status);

    public:
        DecisionTreeStepSystem(const DecisionTreeStepSystem&) = default;
        DecisionTreeStepSystem(DecisionTreeStepSystem&&) = delete;
        DecisionTreeStepSystem& operator=(const DecisionTreeStepSystem&) = delete;
        DecisionTreeStepSystem& operator=(DecisionTreeStepSystem&&) = delete;
        ~DecisionTreeStepSystem() override = default;
    };
}
