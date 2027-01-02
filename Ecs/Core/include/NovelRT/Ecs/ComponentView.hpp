#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include "NovelRT/Exceptions/DuplicateKeyException.hpp"
#include "NovelRT/Exceptions/InvalidOperationException.hpp"
#include <NovelRT/Ecs/CommandList.hpp>
#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityAllocator.hpp>
#include <NovelRT/Exceptions/KeyNotFoundException.hpp>

#include <cstddef>
#include <utility>

namespace NovelRT::Ecs
{
    template<typename TComponent>
    class ComponentBuffer;
    template<typename, typename>
    class SparseSet;

    /**
     * @brief A thread-aware view into a ComponentBuffer that allows for both reading and writing of data.
     *
     * @tparam TComponent The type of component that this view provides access to.
     */
    template<typename TComponent>
    class ComponentView
    {
    private:
        size_t _poolId;
        ComponentBuffer<TComponent>* _componentBuffer;
        EntityAllocator* _entityAllocator;

    public:
        /**
         * @brief Constructs a new ComponentView with the context of the current thread.
         *
         * @param poolId The thread's pool ID.
         * @param targetBuffer The buffer this view wraps.
         * @param entityAllocator The allocator used to validate entity handles.
         */
        ComponentView(size_t poolId,
                      ComponentBuffer<TComponent>* targetBuffer,
                      EntityAllocator* entityAllocator) noexcept
            : _poolId(poolId), _componentBuffer(std::move(targetBuffer)), _entityAllocator(entityAllocator)
        {
        }

        /**
         * @brief Validates an entity handle and queues a component update for ECS synchronisation.
         *
         * @param entity The handle identifying the entity to update.
         * @param instructionState The component update instruction.
         *
         * @exception Exceptions::KeyNotFoundException if the ID is not currently allocated by this ECS instance.
         * @exception std::bad_alloc if memory fails to be allocated as part of this operation.
         */
        void PushComponentUpdateInstruction(EntityHandle entity,
                                            TComponent instructionState) requires AccumulatableComponent<TComponent>
        {
            if (!_entityAllocator->IsValid(entity))
            {
                throw Exceptions::KeyNotFoundException();
            }

            _componentBuffer->PushComponentUpdateInstruction(_poolId, entity, instructionState);
        }

        /**
         * @brief Validates an entity handle and queues a component assignment for ECS synchronisation.
         *
         * The assigned state replaces the existing component state. Assigning the delete instruction state removes the
         * component instead.
         *
         * @param entity The handle identifying the entity to assign the component to.
         * @param instructionState The component state to assign.
         *
         * @exception Exceptions::KeyNotFoundException if the handle is not currently allocated by this ECS instance.
         * @exception Exceptions::InvalidOperationException if the component type does not support assignment.
         * @exception std::bad_alloc if memory fails to be allocated as part of this operation.
         */
        void PushComponentAssignmentInstruction(EntityHandle entity,
                                                TComponent instructionState) requires AssignableComponent<TComponent>
        {
            if (!_entityAllocator->IsValid(entity))
            {
                throw Exceptions::KeyNotFoundException();
            }

            _componentBuffer->PushComponentAssignmentInstruction(_poolId, entity, instructionState);
        }

        /**
         * @brief A small helper method for adding a component instance in its default state to the given entity.
         *
         * Queues a merge update when supported, or an assignment otherwise. A component removal queued in the same
         * frame takes precedence, even if this operation is queued afterwards.
         *
         * @param entity The handle to add the component to.
         * @param initialValue The optional component state to be applied.
         *
         * @exception Exceptions::KeyNotFoundException if the ID is not currently allocated by this ECS instance.
         * @exception std::bad_alloc if memory fails to be allocated as part of this operation.
         */
        void AddComponent(EntityHandle entity, TComponent initialValue = TComponent{})
        {
            if ((_componentBuffer->HasComponent(entity) && !_componentBuffer->IsContextuallyRemoved(_poolId, entity)) ||
                _componentBuffer->IsContextuallyAdded(_poolId, entity))
            {
                throw Exceptions::InvalidOperationException(
                    "Cannot add a component instance to an entity that already has an instance of the given type.");
            }

            if constexpr (AccumulatableComponent<TComponent>)
            {
                PushComponentUpdateInstruction(entity, initialValue);
            }
            else
            {
                PushComponentAssignmentInstruction(entity, initialValue);
            }
        }

        /**
         * @brief Removes the specified component type from a given entity.
         *
         * A removal takes precedence over updates and assignments queued for this component in the same frame, across
         * all worker pools.
         *
         * @param entity The Entityhandle& to remove the component from.
         *
         * @exception Exceptions::KeyNotFoundException if the ID is not currently allocated by this ECS instance.
         * @exception std::bad_alloc if memory fails to be allocated as part of this operation.
         */
        void RemoveComponent(EntityHandle entity)
        {
            if (!_entityAllocator->IsValid(entity))
            {
                throw Exceptions::KeyNotFoundException();
            }

            _componentBuffer->PushComponentRemovalInstruction(_poolId, entity);
        }

        /**
         * @brief Removes all components of the given type from the ECS simulation.
         */
        void RemoveAllComponents()
        {
            for (auto&& [entity, component] : *this)
            {
                RemoveComponent(entity);
            }
        }

        /**
         * @brief Attempts to queue a component addition for the entity currently allocated with the given ID.
         *
         * @param entity The EntityHandle to attach the component to.
         * @param initialValue The initial state of the component. If none is provided, it implicitly defaults to the
         * default state of the component.
         *
         * @return true when the addition is successfully queued. A removal queued in the same frame takes precedence.
         * @return false when ComponentBuffer::HasComponent returns true or if the entity does not exist.
         */
        bool TryAddComponent(EntityHandle entity, TComponent initialValue = TComponent{}) noexcept
        {
            if (_componentBuffer->HasComponent(entity))
            {
                return false;
            }

            try
            {
                AddComponent(entity, initialValue);
            }
            catch (...)
            {
                return false;
            }

            return true;
        }

        /**
         * @brief Attempts to queue component removal for the entity currently allocated with the given ID.
         *
         * @param entity The EntityHandle to remove the component from.
         *
         * @return true if the component was successfully removed.
         * @return false otherwise.
         */
        bool TryRemoveComponent(EntityHandle entity) noexcept
        {
            if (!_componentBuffer->HasComponent(entity))
            {
                return false;
            }

            try
            {
                RemoveComponent(entity);
            }
            catch (...)
            {
                return false;
            }

            return true;
        }

        /**
         * @brief Queues a secondary CommandList<EntityHandle, TComponent> to the ComponentBuffer<TComponent> for
         * execution.
         *
         * @param cmdList the CommandList<EntityHandle, TComponent> to queue.
         */
        void PushExecuteCommandListInstruction(const CommandList<EntityHandle, TComponent>& cmdList)
        {
            _componentBuffer->PushExecuteCommandListInstruction(_poolId, cmdList);
        }

        /**
         * @brief Gets a copy of the component instance attached to this entity.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @param entity The EntityHandle to retrieve the component from.
         *
         * @return A copy of the current state of the component of type TComponent attached to the given entity.
         *
         * @exception Exceptions::KeyNotFoundException if the ID is not currently allocated by this ECS instance.
         * @exception std::bad_alloc if memory fails to be allocated as part of this operation.
         */
        [[nodiscard]] TComponent GetComponent(EntityHandle entity) const
        {
            if (!_entityAllocator->IsValid(entity))
            {
                throw Exceptions::KeyNotFoundException();
            }

            return _componentBuffer->GetComponent(entity);
        }

        /**
         * @brief Verifies if a given entity has a component.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @param entity The target entity to check for an attached component on.
         * @return true if the immutable data contains the given EntityHandle.
         * @return false if there is no entry for the given EntityHandle.
         */
        [[nodiscard]] bool HasComponent(EntityHandle entity) const noexcept
        {
            return _entityAllocator->IsValid(entity) && _componentBuffer->HasComponent(entity);
        }

        /**
         * @brief Attempts to get the component instance attached to this entity.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @param entity The entity to use for fetching the component.
         * @param outComponent The output result for the fetched component, if there is one.
         * @return true if a component was found and returned in outComponent.
         * @return false if no component exists.
         *
         */
        [[nodiscard]] bool TryGetComponent(EntityHandle entity, TComponent& outComponent) const noexcept
        {
            return _entityAllocator->IsValid(entity) && _componentBuffer->TryGetComponent(entity, outComponent);
        }

        /**
         * @brief Gets a copy of the component instance attached to this entity.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method. This is considered an unsafe operation. Before calling this, you must guarantee that the
         * provided entity exists in the read-only portion of the underlying buffer. Please see
         * ComponentView::HasComponent for more information.
         *
         * @param entity The EntityHandle to retrieve the component from.
         *
         * @return A copy of the current state of the component of type TComponent attached to the given entity.
         *
         * @exception Exceptions::KeyNotFoundException if the ID is not currently allocated by this ECS instance.
         * @exception std::bad_alloc if memory fails to be allocated as part of this operation.
         */
        [[nodiscard]] TComponent GetComponentUnsafe(EntityHandle entity) const
        {
            if (!_entityAllocator->IsValid(entity))
            {
                throw Exceptions::KeyNotFoundException();
            }

            return _componentBuffer->GetComponentUnsafe(entity);
        }

        /**
         * @brief Gets the length of the current immutable data snapshot within the buffer.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return The length of the data.
         */
        [[nodiscard]] size_t GetImmutableDataLength() const noexcept
        {
            return _componentBuffer->GetImmutableDataLength();
        }

        /**
         * @brief Gets the beginning forward const iterator state for the immutable data from the underlying
         * ComponentBuffer.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return SparseSet::ConstIterator starting at the beginning.
         */
        [[nodiscard]] typename SparseSet<EntityHandle, TComponent>::ConstIterator begin() const noexcept
        {
            return _componentBuffer->begin();
        }

        /**
         * @brief Gets the end forward const iterator state for the immutable data from the underlying ComponentBuffer.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return ComponentBuffer::ConstIterator starting at the end.
         */
        [[nodiscard]] typename SparseSet<EntityHandle, TComponent>::ConstIterator end() const noexcept
        {
            return _componentBuffer->end();
        }
    };
}
