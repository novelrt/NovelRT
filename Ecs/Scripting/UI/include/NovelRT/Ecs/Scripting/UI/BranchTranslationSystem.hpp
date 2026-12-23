#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.


#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/IEcsSystem.hpp>

#include <NovelRT/ResourceManagement/ResourceLoader.hpp>
#include <NovelRT/Scripting/DecisionTreeStatus.hpp>

#include <optional>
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
            std::optional<size_t> selectedIndex;
            std::string lastPrompt;
        };

        std::unordered_map<EntityHandle, TreeInfo> _activeTrees;
        std::optional<EntityHandle> _upActionHandle;
        std::optional<EntityHandle> _downActionHandle;
        std::optional<EntityHandle> _confirmActionHandle;

        std::string _confirmActionName = "Enter";
        std::string _upActionName = "MenuUp";
        std::string _downActionName = "MenuDown";

        void CleanupInactiveTrees(Catalogue& catalogue);
        void IdentifyNewTrees(Catalogue& catalogue);

        void UpdateContainers(Catalogue& catalogue);

    public:
        BranchTranslationSystem();

        void Update(Timing::Timestamp /*now*/, Timing::Timestamp::duration /*delta*/, Catalogue /*catalogue*/) override;
    };
}
