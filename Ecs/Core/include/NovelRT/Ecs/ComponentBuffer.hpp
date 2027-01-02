#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/CommandList.hpp>
#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/IComponentBuffer.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Exceptions/InvalidOperationException.hpp>
#include <NovelRT/Exceptions/KeyNotFoundException.hpp>
#include <NovelRT/Utilities/Macros.hpp>

#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

namespace NovelRT::Ecs
{
    /**
     * @brief A storage type that manages the storage and modification of the given type concurrently. You should not be
     * instantiating this yourself in a regular setup.
     *
     * Please note that this storage type assumes that the component in question is a simple struct at all times.
     * You should not have component types that are massively complex as there may be many copy instructions that are
     * not SIMDifiable if the type is too complicated. The type T of the ComponentBuffer must be trivially copyable as
     * defined by the C++ language reference. This is due to the internal language binding mechanisms of NovelRT, and is
     * enforced by a check against std::is_trivially_copyable. The type must support equality comparison and assignment;
     * update merging using operator+= is optional.
     *
     * @tparam T The type of component this ComponentBuffer will manage.
     */
    template<typename T>
    class ComponentBuffer final : public IComponentBuffer
    {
    private:
        SparseSet<EntityHandle, T> _rootSet;
        std::vector<CommandList<EntityHandle, T>> _instructions;
        std::optional<std::function<void(T&, const T&)>> _componentUpdateLogic;
        std::optional<std::function<void(T&, const T&)>> _componentAssignmentLogic;
        std::function<bool(const T&, const T&)> _componentComparatorLogic;
        std::string _serialisedTypeName;

    public:
        /**
         * @brief Constructs a new ComponentBuffer for type T. In a regular ECS setup, you should not be instantiating
         * this yourself.
         *
         *
         * @param poolSize The amount of worker threads being utilised in this instance of the ECS.
         * @param serialisedTypeName The type name to use for serialisation of this data type.
         * @param deleteInstructionState The component state to treat as the delete instruction. When this state is
         * passed in during an update, the ComponentBuffer will delete the component from the target entity during
         * resolution.
         */
        ComponentBuffer(size_t poolSize, std::string serialisedTypeName) noexcept
            : _rootSet{},
              _instructions{poolSize},
              _componentComparatorLogic([](const T& lhs, const T& rhs) { return lhs == rhs; }),
              _serialisedTypeName(std::move(serialisedTypeName))
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "Value type must be trivially copyable for use with a ComponentBuffer. See the documentation "
                          "for more information.");

            std::optional<std::function<void(T&, const T&)>> updateLogic{};
            std::optional<std::function<void(T&, const T&)>> assignmentLogic{};

            // for some reason clang is still completely imploding on the code surrounded by the switches
            // below, so I am just leaving it like that. - Matt J.

            // clang-format off
            if constexpr (AccumulatableComponent<T>)
            {
                updateLogic = [](T& target, const T& update)
                { target += update; };
            }

            if constexpr (AssignableComponent<T>)
            {
                assignmentLogic = [](T& target, const T& update)
                { target = update; };
            }
            // clang-format on

            _componentUpdateLogic = updateLogic;
            _componentAssignmentLogic = assignmentLogic;
        }

        /**
         * @brief Handles all modification instructions from all threads and clears the instruction sets in preparation
         * for new instructions incoming for the next update iteration.
         *
         * In a regular ECS setup, you should not have to call this yourself. Please also note that this is not thread
         * safe. Usually, this method is only called by the main thread, and only while no work is currently being
         * processed.
         *
         * @param destroyedEntities The entities that have been explicitly destroyed by all worker threads during the
         * last update cycle.
         */
        void PrepComponentBufferForFrame(const std::vector<EntityHandle>& destroyedEntities) noexcept final
        {
            for (auto& instructions : _instructions)
            {
                instructions.Execute(_rootSet);
            }

            for (EntityHandle entity : destroyedEntities)
            {
                unused(_rootSet.TryRemove(entity));
            }
        }

        /**
         * @brief Checks whether T has supported update and merge logic.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return true if it does.
         * @return false if it doesn't.
         */
        [[nodiscard]] bool HasUpdateLogic() const noexcept
        {
            return _componentUpdateLogic.has_value();
        }

        /**
         * @brief Checks whether T has supported direct assignment logic.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return true if it does.
         * @return false if it doesn't.
         */
        [[nodiscard]] bool HasAssignmentLogic() const noexcept
        {
            return _componentAssignmentLogic.has_value();
        }

        /**
         * @brief Checks if an entity has had a component contextually added to the component buffer, based on a
         * given pool.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @param poolId the pool ID associated with the thread attempting to make the contextual query.
         * @param entity the target entity within this particular ECS instance.
         *
         * @return true if it has been contextually added.
         * @return false if it hasn't.
         */
        [[nodiscard]] bool IsContextuallyAdded(size_t poolId, EntityHandle entity) const
        {
            return _instructions.at(poolId).IsAdded(entity);
        }

        /**
         * @brief Checks if an entity has had a component contextually removed from the component buffer, based on a
         * given pool.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @param poolId the pool ID associated with the thread attempting to make the contextual query.
         * @param entity the target entity within this particular ECS instance.
         *
         * @return true if it has been contextually removed.
         * @return false if it hasn't.
         */
        [[nodiscard]] bool IsContextuallyRemoved(size_t poolId, EntityHandle entity) const
        {
            return _instructions.at(poolId).IsRemoved(entity);
        }

        /**
         * @brief Pushes in an update instruction for the given entity, component and thread pool ID.
         *
         * @param poolId The pool ID associated with the thread attempting to push the update instruction.
         * @param entity The target entity within this particular ECS instance.
         * @param component The instruction as a component state. This should represent the modification you wish to
         * make, as opposed to a final state.
         *
         * @exception std::out_of_range if an invalid poolId is provided.
         * @exception std::bad_alloc if memory allocation fails.
         */
        void PushComponentUpdateInstruction(size_t poolId,
                                            EntityHandle entity,
                                            T component) requires AccumulatableComponent<T>
        {
            _instructions.at(poolId).PushComponentUpdateInstruction(entity, component);
        }

        /**
         * @brief Queues a component assignment for the next frame.
         *
         * The assigned state replaces the existing component state. Assigning the delete instruction state removes the
         * component instead.
         *
         * @param poolId The pool ID associated with the thread attempting to push the assignment instruction.
         * @param entity The target entity within this particular ECS instance.
         * @param component The component state to assign.
         *
         * @exception std::out_of_range if an invalid poolId is provided.
         * @exception std::bad_alloc if memory allocation fails.
         */
        void PushComponentAssignmentInstruction(size_t poolId,
                                                EntityHandle entity,
                                                T component) requires AssignableComponent<T>
        {
            _instructions.at(poolId).PushComponentAssignmentInstruction(entity, component);
        }

        /**
         * @brief Queues a component removal for the next frame.
         *
         * @param poolId The pool ID associated with the thread attempting to push the removal instruction.
         * @param entity The target entity within this particular ECS instance.
         *
         * @exception std::out_of_range if an invalid poolId is provided.
         * @exception std::bad_alloc if memory allocation fails.
         */
        void PushComponentRemovalInstruction(size_t poolId, EntityHandle entity)
        {
            _instructions.at(poolId).PushComponentRemovalInstruction(entity);
        }

        /**
         * @brief Queues a CommandList<EntityHandle, T> for execution for the next frame.
         *
         * @param poolid the pool ID associated with the thread attempting to push the command list.
         * @param cmdList the CommandList<EntityHandle, T> to execute.
         *
         * @exception std::out_of_range if an invalid poolId is provided.
         * @exception std::bad_alloc if memory allocation fails.
         */
        void PushExecuteCommandListInstruction(size_t poolId, const CommandList<EntityHandle, T> cmdList)
        {
            _instructions.at(poolId).PushExecuteCommandListInstruction(cmdList);
        }

        /**
         * @brief Gets a copy of the component instance attached to this entity.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @param entity The entity to use for fetching the component.
         * @return A copy of the current state of the component of type T attached to the given entity.
         * @exception Exceptions::KeyNotFoundException if the given EntityHandle is not present within the set.
         */
        [[nodiscard]] const T& GetComponent(EntityHandle entity) const
        {
            if (!_rootSet.ContainsKey(entity))
            {
                throw Exceptions::KeyNotFoundException();
            }

            return _rootSet[entity];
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
         */
        [[nodiscard]] bool TryGetComponent(EntityHandle entity, T& outComponent) const noexcept
        {
            if (!HasComponent(entity))
            {
                return false;
            }

            outComponent = GetComponentUnsafe(entity);
            return true;
        }

        /**
         * @brief Gets a copy of the component instance attached to this entity.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method. This is considered an unsafe operation. Before calling this, you must guarantee that the
         * provided entity exists in the read-only portion of the underlying buffer. Please see
         * ComponentBuffer::HasComponent for more information.
         *
         * @param entity The entity to use for fetching the component.
         * @return A copy of the current state of the component of type T attached to the given entity.
         */
        [[nodiscard]] T GetComponentUnsafe(EntityHandle entity) const noexcept
        {
            return _rootSet[entity];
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
            return _rootSet.ContainsKey(entity);
        }

        /**
         * @brief Gets the serialised type name used for the loading and unloading to and from serialised data.
         *
         * @return The serialised type name as a string.
         */
        [[nodiscard]] const std::string& GetSerialisedTypeName() const noexcept
        {
            return _serialisedTypeName;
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
            return _rootSet.Length();
        }

        /**
         * @brief Gets the beginning forward const iterator state for the immutable data in this ComponentBuffer.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return SparseSet::ConstIterator starting at the beginning.
         */
        [[nodiscard]] typename SparseSet<EntityHandle, T>::ConstIterator begin() const noexcept
        {
            return _rootSet.begin();
        }

        /**
         * @brief Gets the end forward const iterator state for the immutable data in this ComponentBuffer.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return SparseSet::ConstIterator starting at the end.
         */
        [[nodiscard]] typename SparseSet<EntityHandle, T>::ConstIterator end() const noexcept
        {
            return _rootSet.end();
        }
    };
}
