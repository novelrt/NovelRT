#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/EcsUtils.hpp>
#include <functional>

namespace NovelRT::Ecs
{
    struct EntityHandle
    {
        uint64_t Id : 32;
        uint64_t Generation : 32;

        constexpr EntityHandle(uint64_t id, uint64_t generation) noexcept : Id(id), Generation(generation)
        {
        }

        explicit constexpr EntityHandle(size_t value) noexcept : Id(value & 0xFFFFFFFFULL), Generation(value >> 32)
        {
        }

        constexpr EntityHandle() noexcept : Id(0ULL), Generation(0ULL)
        {
        }

        constexpr EntityHandle(const EntityHandle&) noexcept = default;
        constexpr EntityHandle(EntityHandle&&) noexcept = default;

        constexpr EntityHandle& operator=(EntityHandle&&) noexcept = default;
        constexpr EntityHandle& operator=(const EntityHandle&) noexcept = default;

        bool operator==(const EntityHandle& other) const noexcept
        {
            return Id == other.Id && Generation == other.Generation;
        }

        bool operator<(const EntityHandle& other) const noexcept
        {
            if (Id != other.Id)
            {
                return Id < other.Id;
            }

            return Generation < other.Generation;
        }

        [[nodiscard]] explicit constexpr operator size_t() const noexcept
        {
            return (static_cast<size_t>(Generation) << 32) | Id;
        }
    };

}

template<>
struct std::hash<NovelRT::Ecs::EntityHandle>
{
    [[nodiscard]] size_t operator()(const NovelRT::Ecs::EntityHandle& handle) const noexcept
    {
        return std::hash<size_t>{}(static_cast<size_t>(handle));
    }
};
