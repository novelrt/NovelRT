#pragma once

#include <NovelRT/Ecs/EcsUtils.hpp>

#include <limits>

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

namespace NovelRT::Ecs::UI::Components
{
    struct UIWidgetContainer
    {
        std::string* title;
        bool closeable = false;
        bool backgroundVisible = true;

        inline UIWidgetContainer& operator+=(const UIWidgetContainer& other)
        {
            delete title;

            *this = other;
            return *this;
        }

        [[nodiscard]] inline bool operator==(const UIWidgetContainer& other) const noexcept
        {
            return title == other.title && closeable == other.closeable && backgroundVisible == other.backgroundVisible;
        }
    };
}
