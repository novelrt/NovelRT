#pragma once

#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Input/KeyState.hpp>
#include <cstdint>

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

namespace NovelRT::Ecs::Input::Components
{
    struct InputEventComponent
    {
        EntityHandle actionId;
        NovelRT::Input::KeyState state;
        float mousePositionX;
        float mousePositionY;

        inline InputEventComponent& operator+=(const InputEventComponent& other) noexcept
        {
            actionId = other.actionId;
            state = other.state;
            mousePositionX = other.mousePositionX;
            mousePositionY = other.mousePositionY;
            return *this;
        };

        [[nodiscard]] inline bool operator==(const InputEventComponent& other) const noexcept
        {
            return actionId == other.actionId;
        }
    };
}
