// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <algorithm>
#include <atomic>
#include <bit>
#include <ranges>

#include <NovelRT/Ecs/EntityAllocator.hpp>
#include <NovelRT/Exceptions/KeyNotFoundException.hpp>

namespace NovelRT::Ecs
{
    constexpr uint64_t EntityAllocator::IdToLivenessIndex(uint64_t id) const noexcept
    {
        return id >> 6;
    }

    constexpr uint64_t EntityAllocator::IdToBitIndex(uint64_t id) const noexcept
    {
        // subtract from 63 here to reverse the order in the bitmap (so it's LTR as one would expect)
        return 63 - (id & 0x3F);
    }

    constexpr uint64_t EntityAllocator::LivenessIndexToMinId(uint64_t index) const noexcept
    {
        return index << 6;
    }

    constexpr uint64_t EntityAllocator::NextFreeHandle()
    {
        auto lastAllocated = _lastId.load(std::memory_order_relaxed);
        for (auto i = IdToLivenessIndex(lastAllocated); i < sizeof(_liveEntityData); i++)
        {
            auto live = _liveEntityData[i].load(std::memory_order_relaxed);
            // skip fully allocated blocks
            if (live == std::numeric_limits<uint64_t>::max())
            {
                continue;
            }

            return LivenessIndexToMinId(i) + static_cast<uint64_t>(std::countl_one(live));
        }

        return 0ULL; // FIXME: the fuck do I do here? - Matt J.
    }

    bool EntityAllocator::MarkEntityAllocated(uint64_t id)
    {
        auto idx = IdToLivenessIndex(id);
        auto current = _liveEntityData[idx].load(std::memory_order_relaxed);
        uint64_t bitToSet = (1 << IdToBitIndex(id)); // defaults to int if type is not specified - Matt J.

        while (true)
        {
            // If the entity was already marked in use elsewhere, fail out.
            if (current & bitToSet)
            {
                return false;
            }

            // Attempt to mark the entity as in use.
            auto desired = current | bitToSet;
            if (_liveEntityData[idx].compare_exchange_strong(current, desired, std::memory_order_release,
                                                             std::memory_order_relaxed))
            {
                // We don't actually care if it's the most recent value, just a best effort approximation.
                _lastId.store(id, std::memory_order_relaxed);

                return true;
            }
        }
    }
    void EntityAllocator::MarkEntityFree(uint64_t id)
    {
        auto idx = IdToLivenessIndex(id);
        auto current = _liveEntityData[idx].load(std::memory_order_relaxed);
        uint64_t bitToCheck = 1 << IdToBitIndex(id);
        uint64_t bitmask = ~bitToCheck;

        while (true)
        {
            // Attempt to mark the entity as free
            auto desired = current & bitmask;
            if (_liveEntityData[idx].compare_exchange_weak(current, desired, std::memory_order_release,
                                                           std::memory_order_relaxed))
            {
                return;
            }
        }
    }

    EntityAllocator::EntityAllocator() : _lastId(0ULL), _generationData{}, _liveEntityData{}
    {
    }

    EntityAllocator::EntityAllocator(const EntityAllocator& other) noexcept
        : _lastId(other._lastId.load()), _generationData{}, _liveEntityData{}
    {
        std::ranges::copy(other._generationData | std::views::transform([](const auto& x) { return x.load(); }),
                          _generationData.begin());

        std::ranges::copy(other._liveEntityData | std::views::transform([](const auto& x) { return x.load(); }),
                          _liveEntityData.begin());
    }

    EntityAllocator::EntityAllocator(EntityAllocator&& other) noexcept
        : _lastId(other._lastId.load()), _generationData{}, _liveEntityData{}
    {
        std::ranges::copy(other._generationData | std::views::transform([](const auto& x) { return x.load(); }),
                          _generationData.begin());

        std::ranges::copy(other._liveEntityData | std::views::transform([](const auto& x) { return x.load(); }),
                          _liveEntityData.begin());
    }

    EntityAllocator& EntityAllocator::operator=(const EntityAllocator& other) noexcept
    {
        _lastId = other._lastId.load();

        std::ranges::copy(other._generationData | std::views::transform([](const auto& x) { return x.load(); }),
                          _generationData.begin());

        std::ranges::copy(other._liveEntityData | std::views::transform([](const auto& x) { return x.load(); }),
                          _liveEntityData.begin());

        return *this;
    }

    EntityAllocator& EntityAllocator::operator=(EntityAllocator&& other) noexcept
    {
        _lastId = other._lastId.load();

        std::ranges::copy(other._generationData | std::views::transform([](const auto& x) { return x.load(); }),
                          _generationData.begin());

        std::ranges::copy(other._liveEntityData | std::views::transform([](const auto& x) { return x.load(); }),
                          _liveEntityData.begin());

        return *this;
    }

    EntityHandle EntityAllocator::Allocate()
    {
        while (true)
        {
            auto id = NextFreeHandle();
            if (MarkEntityAllocated(id))
            {
                uint64_t currentGeneration = _generationData[id].load(std::memory_order_relaxed);
                return {currentGeneration, id};
            }
        }
    }

    void EntityAllocator::Free(EntityHandle handle)
    {
        auto currentGeneration = _generationData[handle.Id].load(std::memory_order_relaxed);

        // If the id is from a prior generation, we know it was already freed.
        if (handle.Generation < currentGeneration)
        {
            return;
        }

        MarkEntityFree(handle.Id);
        _generationData[handle.Id].fetch_add(1, std::memory_order::relaxed);
    }

    bool EntityAllocator::IsValid(EntityHandle handle) const noexcept
    {
        auto idx = IdToLivenessIndex(handle.Id);
        auto current = _liveEntityData[idx].load(std::memory_order_relaxed);
        uint64_t bitToSet = (1 << IdToBitIndex(handle.Id));

        return (current & bitToSet) != 0;
    }
}
