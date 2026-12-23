#pragma once

#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Input/KeyState.hpp>

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

namespace NovelRT::Ecs::Input::Components
{
    struct InputEventComponent
    {
        NovelRT::Ecs::EntityHandle actionHandle;
        NovelRT::Input::KeyState state = NovelRT::Input::KeyState::Idle;
        NovelRT::Input::KeyState previousState = NovelRT::Input::KeyState::Idle;
        float mousePositionX;
        float mousePositionY;

        [[nodiscard]] bool WasPressedThisFrame() const noexcept
        {
            return state == NovelRT::Input::KeyState::KeyDown &&
                previousState != NovelRT::Input::KeyState::KeyDown;
        }

        [[nodiscard]] bool WasReleasedThisFrame() const noexcept
        {
            return state == NovelRT::Input::KeyState::KeyUp &&
                previousState != NovelRT::Input::KeyState::KeyUp;
        }

        inline InputEventComponent& operator+=(const InputEventComponent& other) noexcept
        {
            actionHandle = other.actionHandle;
            state = other.state;
            mousePositionX = other.mousePositionX;
            mousePositionY = other.mousePositionY;
            return *this;
        };

        [[nodiscard]] inline bool operator==(const InputEventComponent& other) const noexcept
        {
            return actionHandle == other.actionHandle &&
                   state == other.state &&
                   mousePositionX == other.mousePositionX &&
                   mousePositionY == other.mousePositionY;
        }
    };
}
