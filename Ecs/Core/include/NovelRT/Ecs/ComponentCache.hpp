#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/IComponentBuffer.hpp>
#include <NovelRT/Utilities/Event.hpp>

#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace NovelRT::Ecs
{
    /**
     * @brief Stores all ComponentBuffer instances currently initialised for this instance of the ECS. You should not be
     * instantiating this yourself in a regular setup.
     *
     */
    class ComponentCache
    {
    private:
        std::unordered_map<ComponentTypeId, std::unique_ptr<IComponentBuffer>> _componentMap;
        size_t _poolSize;
        NovelRT::Utilities::Event<const std::vector<EntityHandle>&> _bufferPrepEvent;

        std::unique_ptr<IComponentBuffer> CreateContainer(
            size_t sizeOfDataType,
            const std::function<bool(const void*, const void*)>& componentComparatorLogic,
            const std::optional<std::function<void(void*, const void*, size_t)>>& componentUpdateLogic,
            const std::optional<std::function<void(void*, const void*, size_t)>>& componentAssignmentLogic,
            const std::string& serialisedTypeName) const;

    public:
        /**
         * @brief Constructs a new ComponentCache with a given thread pool size.
         *
         * @param poolSize The amount of worker threads to allocate for.
         */
        explicit ComponentCache(size_t poolSize) noexcept;

        /**
         * @brief Registers a new component type to the cache.
         *
         * This method allocates a new ComponentBuffer instance for T and stores it internally.
         * This method is not thread safe. as a result, all components should be registered before any iterations of the
         * ECS are performed. If this is executed concurrently, it is highly likely you will end up with a segfault.
         *
         * @tparam T The component type to register.
         * @param deleteInstructionState The instruction state for the component used for recognising a delete
         * instruction.
         *
         * @exception std::bad_alloc when a ComponentBuffer could not be allocated in memory for the given component
         * type.
         */
        template<typename T>
        void RegisterComponentType(const std::string& serialisedTypeName)
        {
            std::optional<std::function<void(T&, const T&)>> updateLogic{};
            std::optional<std::function<void(T&, const T&)>> assignmentLogic{};

            // for some reason clang is still completely imploding on the code surrounded by the switches
            // below, so I am just leaving it like that. - Matt J.

            // clang-format off
            if constexpr (requires(T& target, const T& update) { target += update; })
            {
                updateLogic = [](T& target, const T& update)
                { target += update; };
            }

            if constexpr (requires(T& target, const T& update) { target = update; })
            {
                assignmentLogic = [](T& target, const T& update)
                { target = update; };
            }
            // clang-format on

            std::unique_ptr<IComponentBuffer> ptr = std::make_unique<ComponentBuffer<T>>(_poolSize, serialisedTypeName);
            _bufferPrepEvent += [ptrLocal = ptr.get()](auto vec) { ptrLocal->PrepComponentBufferForFrame(vec); };
            _componentMap.emplace(GetComponentTypeId<T>(), std::move(ptr));
        }

        /**
         * @brief Returns a pointer to the memory container associated with this ID without type information.
         *
         * TODO: docs
         *
         * @param id
         * @return
         */
        [[nodiscard]] IComponentBuffer* GetComponentBufferById(ComponentTypeId id) const;

        /**
         * @brief Get the ComponentBuffer instance that manages the specified component type.
         *
         * This is a pure method. Retrieving the ComponentBuffer and then discarding it has no effect and introduces the
         * overhead of a method call.
         *
         * @tparam T The component type that the returned ComponentBuffer manages.
         * @return The ComponentBuffer for type T mapped to the correct memory container.
         *
         * @exception std::out_of_range if the specified component type has not been registered.
         */
        template<typename T>
        [[nodiscard]] ComponentBuffer<T>* GetComponentBuffer()
        {
            return static_cast<ComponentBuffer<T>*>(GetComponentBufferById(GetComponentTypeId<T>()));
        }

        /**
         * @brief Prepares all ComponentBuffer instances for the next update cycle.
         *
         * This method is not thread safe. It should also not be explicitly called by the end user in a regular ECS
         * setup.
         *
         * @param entitiesToDelete All entities that were explicitly pushed for deletion in the last update cycle.
         */
        void PrepAllBuffersForNextFrame(const std::vector<EntityHandle>& entitiesToDelete) noexcept;

        /**
         * @brief Gets all the currently registered ComponentBufferMemoryContainer instances.
         *
         * This is a pure method. Retrieving the list and discarding will incur a large performance hit for no gain.
         * This method has to construct the collection on each invocation, use this sparingly.
         *
         * @return A collection of pointers to the registered ComponentBufferMemoryContainer instances.
         */
        [[nodiscard]] std::vector<IComponentBuffer*> GetAllComponentBuffers() const noexcept;
    };
}
