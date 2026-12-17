// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/ComponentBufferMemoryContainer.hpp>
#include <NovelRT/Ecs/ComponentCache.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/SparseSetMemoryContainer.hpp>

#include <memory>

namespace NovelRT::Ecs
{
    ComponentCache::ComponentCache(size_t poolSize) noexcept
        : _componentMap(std::unordered_map<ComponentTypeId, std::shared_ptr<ComponentBufferMemoryContainer>>{}),
          _poolSize(poolSize),
          _bufferPrepEvent(Utilities::Event<const std::vector<EntityHandle>&>())
    {
    }

    std::shared_ptr<ComponentBufferMemoryContainer> ComponentCache::CreateContainer(
        size_t sizeOfDataType,
        const std::byte* deleteInstructionState,
        const std::function<bool(const void*, const void*)>& componentComparisonLogic,
        const std::optional<std::function<void(void*, const void*, size_t)>>& componentUpdateLogic,
        const std::optional<std::function<void(void*, const void*, size_t)>>& componentAssignmentLogic,
        const std::string& serialisedTypeName) const
    {
        return std::make_shared<ComponentBufferMemoryContainer>(_poolSize, deleteInstructionState, sizeOfDataType,
                                                                componentComparisonLogic, componentUpdateLogic,
                                                                componentAssignmentLogic, serialisedTypeName);
    }

    ComponentTypeId ComponentCache::RegisterComponentTypeUnsafe(
        size_t sizeOfDataType,
        const std::byte* deleteInstructionState,
        const std::function<bool(const void*, const void*)>& componentComparisonLogic,
        const std::optional<std::function<void(void*, const void*, size_t)>>& componentUpdateLogic,
        const std::optional<std::function<void(void*, const void*, size_t)>>& componentAssignmentLogic,
        const std::string& serialisedTypeName)
    {
        static AtomFactory& _componentTypeIdFactory = AtomFactoryDatabase::GetFactory("ComponentTypeId");

        ComponentTypeId returnId = _componentTypeIdFactory.GetNext();
        std::shared_ptr<ComponentBufferMemoryContainer> ptr =
            CreateContainer(sizeOfDataType, deleteInstructionState, componentComparisonLogic, componentUpdateLogic,
                            componentAssignmentLogic, serialisedTypeName);
        _bufferPrepEvent += [ptr](auto vec) { ptr->PrepContainerForFrame(vec); };
        _componentMap.emplace(returnId, ptr);
        return returnId;
    }

    std::shared_ptr<ComponentBufferMemoryContainer> ComponentCache::GetComponentBufferById(ComponentTypeId id) const
    {
        return _componentMap.at(id);
    }

    void ComponentCache::PrepAllBuffersForNextFrame(const std::vector<EntityHandle>& entitiesToDelete) noexcept
    {
        _bufferPrepEvent(entitiesToDelete);
    }
} // namespace NovelRT::Ecs
