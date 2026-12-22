#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/IEcsSystem.hpp>

#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/ResourceManagement/ResourceLoader.hpp>
#include <NovelRT/Scripting/DecisionTreeStatus.hpp>

#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <unordered_map>

namespace NovelRT::Ecs::Scripting::Graphics
{
    class ScriptingGraphicsSystem : public NovelRT::Ecs::IEcsSystem
    {
    private:
        struct CharacterInfo
        {
            std::unordered_map<std::string, uuids::uuid> knownPoses;
            std::vector<std::tuple<std::optional<std::string>, SystemId>> runningAnimations;
            uuids::uuid activePose;
            NovelRT::Ecs::EntityHandle sprite;
        };

        struct TreeInfo
        {
            std::unordered_map<std::string, CharacterInfo> knownCharacters;
        };

        std::shared_ptr<NovelRT::ResourceManagement::ResourceLoader> _resourceLoader;

        std::unordered_map<EntityHandle, TreeInfo> _activeTrees;

        void CleanupInactiveTrees(Catalogue& catalogue);
        void IdentifyNewTrees(Catalogue& catalogue);

        void UpdateCharacterInformation(Catalogue& catalogue);

        void ApplySpriteUpdates(Catalogue& catalogue);

    public:
        ScriptingGraphicsSystem(
            const std::shared_ptr<NovelRT::ResourceManagement::ResourceLoader>& resourceLoader);

        void Update(Timing::Timestamp, Timing::Timestamp::duration, Catalogue);
    };
}
