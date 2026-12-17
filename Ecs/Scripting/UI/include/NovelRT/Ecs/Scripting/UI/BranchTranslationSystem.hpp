#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/IEcsSystem.hpp>

#include <NovelRT/ResourceManagement/ResourceLoader.hpp>
#include <NovelRT/Scripting/DecisionTreeStatus.hpp>

#include <NovelRT/Ecs/EntityHandle.hpp>
#include <memory>
#include <unordered_map>

namespace NovelRT::Ecs::Scripting::UI
{
    class BranchTranslationSystem : public NovelRT::Ecs::IEcsSystem
    {
    private:
        struct TreeInfo
        {
            EntityHandle messageContainer;
            EntityHandle message;

            EntityHandle choiceContainer;
            std::vector<EntityHandle> choices;
        };

        std::unordered_map<EntityHandle, TreeInfo> _activeTrees;

        void CleanupInactiveTrees(Catalogue& catalogue);
        void IdentifyNewTrees(Catalogue& catalogue);

        void UpdateContainers(Catalogue& catalogue);

    public:
        BranchTranslationSystem();

        void Update(Timing::Timestamp /*now*/, Timing::Timestamp::duration /*delta*/, Catalogue /*catalogue*/) override;
    };
}
