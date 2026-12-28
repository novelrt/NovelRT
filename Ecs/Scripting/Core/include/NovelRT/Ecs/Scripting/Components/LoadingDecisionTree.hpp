#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/DecisionTree.hpp>
#include <uuid.h>

namespace NovelRT::Ecs::Scripting::Components
{
    struct LoadingDecisionTree
    {
        uuids::uuid assetId{};

        [[nodiscard]] inline bool operator==(const LoadingDecisionTree& other) const noexcept
        {
            return assetId == other.assetId;
        }
    };
}
