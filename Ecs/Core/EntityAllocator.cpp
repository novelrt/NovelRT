// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <limits>
#include <stdexcept>
#include <utility>

#include <NovelRT/Ecs/EntityAllocator.hpp>
#include <NovelRT/Exceptions/KeyNotFoundException.hpp>

namespace NovelRT::Ecs
{
    const EntityAllocator::GenerationAllocationState* EntityAllocator::GetGenerationIfTracked(
        uint32_t entity) const noexcept
    {
        auto it = _generationStates.find(entity);

        if (it != _generationStates.end())
        {
            return &it->second;
        }

        return nullptr;
    }

    EntityAllocator::EntityAllocator()
        : _generationStates{}, _freedEntities{}, _accessMutex(std::make_unique<tbb::rw_mutex>())
    {
    }

    EntityAllocator::GenerationAllocationState* EntityAllocator::GetGenerationIfTracked(uint32_t entity) noexcept
    {
        // TODO: Find a better way to do this than just duplicating code because of the const constraint. - Matt J.
        auto it = _generationStates.find(entity);

        if (it != _generationStates.end())
        {
            return &it->second;
        }

        return nullptr;
    }

    EntityHandle EntityAllocator::Allocate()
    {
        tbb::rw_mutex::scoped_lock lock(*_accessMutex);

        static auto& factory = AtomFactoryDatabase::GetFactory("EntityHandle");

        if (!_freedEntities.empty())
        {
            uint32_t freedEntity = _freedEntities.back();
            _freedEntities.pop_back();

            auto& state = _generationStates.at(freedEntity);

            state.Generation++;
            state.IsCurrentlyAllocated = true;

            return {freedEntity, state.Generation};
        }

        const auto rawId = factory.GetNext();
        if (rawId > std::numeric_limits<uint32_t>::max())
        {
            throw std::overflow_error("Entity ID space exhausted");
        }

        auto newEntity = static_cast<uint32_t>(rawId);
        uint32_t generation = 0;

        _generationStates.emplace(newEntity,
                                  GenerationAllocationState{.Generation = generation, .IsCurrentlyAllocated = true});

        return {newEntity, generation};
    }

    void EntityAllocator::Free(const EntityHandle& handle)
    {
        tbb::rw_mutex::scoped_lock lock(*_accessMutex);

        auto* generation = GetGenerationIfTracked(static_cast<uint32_t>(handle.Id));

        if (generation == nullptr || !generation->IsCurrentlyAllocated || generation->Generation != handle.Generation)
        {
            return;
        }

        _freedEntities.emplace_back(static_cast<uint32_t>(handle.Id));

        generation->IsCurrentlyAllocated = false;
    }

    EntityHandle EntityAllocator::CreateHandleForAllocated(uint32_t entity) const
    {
        tbb::rw_mutex::scoped_lock lock(*_accessMutex, false);

        const auto* generation = GetGenerationIfTracked(entity);

        if (generation == nullptr || !generation->IsCurrentlyAllocated)
        {
            throw Exceptions::KeyNotFoundException();
        }

        return {entity, generation->Generation};
    }

    bool EntityAllocator::IsValid(const EntityHandle& handle) const noexcept
    {
        tbb::rw_mutex::scoped_lock lock(*_accessMutex, false);

        const auto* generation = GetGenerationIfTracked(static_cast<uint32_t>(handle.Id));

        return generation != nullptr && generation->IsCurrentlyAllocated && generation->Generation == handle.Generation;
    }
}
