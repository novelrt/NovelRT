#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Utilities/Atom.hpp>

#include <array>
#include <atomic>

namespace NovelRT::Ecs
{
    class EntityAllocator
    {
    private:
        static constexpr auto MaxEntityId = ([]{
        EntityHandle tmp{0ULL, 0ULL};
        tmp.Id = ~0ULL;
        return tmp.Id;})();

        std::atomic<uint64_t> _lastId;
        std::array<std::atomic<uint64_t>, MaxEntityId> _generationData;
        std::array<std::atomic<uint64_t>, MaxEntityId / (sizeof(uint64_t) * 8)> _liveEntityData;

        [[nodiscard]] constexpr uint64_t IdToLivenessIndex(uint64_t id) const noexcept;

        [[nodiscard]] constexpr uint64_t IdToBitIndex(uint64_t id) const noexcept;

        [[nodiscard]] constexpr uint64_t LivenessIndexToMinId(uint64_t index) const noexcept;

        constexpr uint64_t NextFreeHandle();

        bool MarkEntityAllocated(uint64_t id);

        void MarkEntityFree(uint64_t id);

    public:
        EntityAllocator();
        ~EntityAllocator() = default;
        EntityAllocator(EntityAllocator&& other) noexcept;
        EntityAllocator(const EntityAllocator& other) noexcept;
        EntityAllocator& operator=(const EntityAllocator& other) noexcept;
        EntityAllocator& operator=(EntityAllocator&& other) noexcept;

        /**
         * @brief Allocates a brand new entity and begins internal tracking.
         *
         * @details If a previously freed entity is available, the entity
         * will be recycled here.
         *
         * @exception std::bad_alloc if it fails to allocate. This should not be occuring unless
         * the computer is out of memory.
         *
         * @return an EntityHandle that is guaranteed to be valid.
         */
        [[nodiscard]] EntityHandle Allocate();

        /**
         * @brief Frees the EntityHandle associated with this EntityHandle, if valid.
         *
         * @details If the provided EntityHandle is invalid, it will simply abort silently.
         *
         * @exception std::bad_alloc if it fails to reorganise allocated memory during the Free attempt.
         * This should not be occuring unless the computer ran out of memory.
         */
        void Free(EntityHandle handle);

        /**
         * @brief Checks if a given EntityHandle is currently valid or not.
         *
         * @details The EntityAllocator currently will recycle generations if it loops from SIZE_MAX to 0ULL.
         * If you have handles that you are still storing that were previously invalid, they will become valid
         * again should the relevant generation be reached.
         *
         * @return true if it is valid, false if it isn't.
         */
        [[nodiscard]] bool IsValid(EntityHandle handle) const noexcept;
    };
}
