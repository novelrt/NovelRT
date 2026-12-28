#pragma once

#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Input/KeyState.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

namespace NovelRT::Ecs::Input::Components
{
    struct InputMappingComponent
    {
        static constexpr size_t ActionNameMaxLength = 64;
        static constexpr size_t KeyCapacity = 32;
        static constexpr size_t MaxBindings = 4;

        std::array<char, ActionNameMaxLength> actionName{};
        std::array<std::array<char, KeyCapacity>, MaxBindings> keyIdentifiers{};
        uint8_t bindingCount = 0;

        [[nodiscard]] std::string_view GetActionName() const noexcept
        {
            return {actionName.data()};
        }

        [[nodiscard]] std::string_view GetKeyIdentifier(size_t index) const noexcept
        {
            return {keyIdentifiers[index].data()};
        }

        [[nodiscard]] bool HasBinding(std::string_view keyIdentifier) const noexcept
        {
            for (size_t i = 0; i < bindingCount; ++i)
            {
                if (GetKeyIdentifier(i) == keyIdentifier)
                {
                    return true;
                }
            }

            return false;
        }

        [[nodiscard]] bool SetActionName(std::string_view name) noexcept
        {
            if (name.empty() || name.size() >= ActionNameMaxLength)
            {
                return false;
            }

            actionName.fill('\0');
            std::ranges::copy(name, actionName.begin());
            return true;
        }

        [[nodiscard]] bool AppendBinding(std::string_view keyIdentifier) noexcept
        {
            if (keyIdentifier.empty() || keyIdentifier.size() >= KeyCapacity || bindingCount >= MaxBindings)
            {
                return false;
            }

            if (HasBinding(keyIdentifier))
            {
                return true;
            }

            auto& slot = keyIdentifiers[bindingCount];
            slot.fill('\0');
            std::ranges::copy(keyIdentifier, slot.begin());
            bindingCount++;
            return true;
        }

        [[nodiscard]] bool operator==(const InputMappingComponent& other) const noexcept
        {
            return actionName == other.actionName && keyIdentifiers == other.keyIdentifiers &&
                   bindingCount == other.bindingCount;
        }
    };
}
