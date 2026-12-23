#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/IEcsSystem.hpp>

#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/ResourceManagement/ResourceLoader.hpp>
#include <NovelRT/Scripting/DecisionTreeStatus.hpp>

#include <optional>
#include <unordered_map>

namespace NovelRT::Ecs::Scripting::UI
{
    class SpokenLineTranslationSystem : public NovelRT::Ecs::IEcsSystem
    {
    private:
        struct TreeInfo
        {
            EntityHandle container;
            EntityHandle speaker;
            EntityHandle message;
            EntityHandle next;
        };

        std::unordered_map<EntityHandle, TreeInfo> _activeTrees;
        std::optional<EntityHandle> _confirmActionHandle;
        std::string _confirmActionName = "Enter";

        void CleanupInactiveTrees(Catalogue& catalogue);
        void IdentifyNewTrees(Catalogue& catalogue);

        void UpdateContainers(Catalogue& catalogue);

    public:
        SpokenLineTranslationSystem();

        void Update(Timing::Timestamp, Timing::Timestamp::duration, Catalogue) override;
    };
}
