// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/ComponentBufferMemoryContainer.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/SparseSetMemoryContainer.hpp>
#include <NovelRT/Exceptions/InvalidOperationException.hpp>
#include <NovelRT/Exceptions/KeyNotFoundException.hpp>

#include <NovelRT/Utilities/Macros.hpp>
#include <NovelRT/Utilities/Memory.hpp>

#include <stdexcept>
#include <utility>

namespace NovelRT::Ecs
{
    ComponentBufferMemoryContainer::ComponentBufferMemoryContainer(
        size_t poolSize,
        size_t sizeOfDataTypeInBytes,
        std::function<bool(const void*, const void*)> componentComparatorLogic,
        std::optional<std::function<void(void*, const void*, size_t)>> componentUpdateLogic,
        std::optional<std::function<void(void*, const void*, size_t)>> componentAssignmentLogic,
        std::string serialisedTypeName)
        : _rootSet(SparseSetMemoryContainer(sizeOfDataTypeInBytes)),
          _instructions{poolSize},
          _sizeOfDataTypeInBytes(sizeOfDataTypeInBytes),
          _componentUpdateLogic(std::move(componentUpdateLogic)),
          _componentAssignmentLogic(std::move(componentAssignmentLogic)),
          _componentComparatorLogic(std::move(componentComparatorLogic)),
          _serialisedTypeName(std::move(serialisedTypeName))
    {
        if (!_componentUpdateLogic.has_value() && !_componentAssignmentLogic.has_value())
        {
            throw std::invalid_argument(
                "A component buffer must have at least one method for updating component data.");
        }
    }

    void ComponentBufferMemoryContainer::PrepContainerForFrame(
        const std::vector<EntityHandle>& destroyedEntities) noexcept
    {
        for (auto& instructions : _instructions)
        {
            for (const auto& instruction : instructions)
            {
                std::visit([this](auto&& arg)
                {
                    using T = std::decay_t<decltype(arg)>;
                    if constexpr (std::is_same_v<T, UpdateInstruction> || std::is_same_v<T, AssignInstruction>)
                    {
                        auto id = static_cast<size_t>(arg.entity);

                        if (!_rootSet.ContainsKey(id))
                        {
                            _rootSet.Insert(id, nullptr);
                        }

                        if constexpr (std::is_same_v<T, AssignInstruction>)
                        {
                            _componentAssignmentLogic.value()(_rootSet[id].GetDataHandle(), arg.data, _sizeOfDataTypeInBytes);
                        }
                        else
                        {
                            _componentUpdateLogic.value()(_rootSet[id].GetDataHandle(), arg.data, _sizeOfDataTypeInBytes);
                        }
                    }
                    else if constexpr (std::is_same_v<T, RemoveInstruction>)
                    {
                        auto id = static_cast<size_t>(arg.entity);
                        _rootSet.Remove(id);
                    }
                    else
                    {
                        static_assert(false, "Non-exhaustive visitor!");
                    }
                }, instruction);
            }

            instructions.clear();
        }

        for (EntityHandle entity : destroyedEntities)
        {
            unused(_rootSet.TryRemove(static_cast<size_t>(entity)));
        }
    }

    void ComponentBufferMemoryContainer::PushComponentRemovalInstruction(size_t poolId,
                                                                         EntityHandle entity)
    {
        _instructions[poolId].push_back(RemoveInstruction{ .entity = entity });
    }

    void ComponentBufferMemoryContainer::PushComponentUpdateInstruction(size_t poolId,
                                                                        EntityHandle entity,
                                                                        const void* componentData)
    {
        if (!_componentUpdateLogic.has_value())
        {
            throw Exceptions::InvalidOperationException(
                "Attempted to apply an update merge instruction when no logic was supplied.");
        }

        _instructions[poolId].push_back(UpdateInstruction{ .entity = entity, .data = componentData });
    }

    void ComponentBufferMemoryContainer::PushComponentAssignmentInstruction(size_t poolId,
                                                                            EntityHandle entity,
                                                                            const void* componentData)
    {
        if (!_componentAssignmentLogic.has_value())
        {
            throw Exceptions::InvalidOperationException(
                "Attempted to apply an assignment instruction when no logic was supplied.");
        }

        _instructions[poolId].push_back(AssignInstruction{ .entity = entity, .data = componentData });
    }

    ComponentBufferMemoryContainer::ImmutableDataView ComponentBufferMemoryContainer::GetComponent(
        EntityHandle entity) const
    {
        if (!_rootSet.ContainsKey(static_cast<size_t>(entity)))
        {
            throw Exceptions::KeyNotFoundException();
        }

        return ComponentBufferMemoryContainer::ImmutableDataView(_rootSet[static_cast<size_t>(entity)].GetDataHandle(),
                                                                 static_cast<size_t>(entity));
    }

    ComponentBufferMemoryContainer::ImmutableDataView ComponentBufferMemoryContainer::GetComponentUnsafe(
        EntityHandle entity) const noexcept
    {
        return ComponentBufferMemoryContainer::ImmutableDataView(_rootSet[static_cast<size_t>(entity)].GetDataHandle(),
                                                                 static_cast<size_t>(entity));
    }

    bool ComponentBufferMemoryContainer::HasComponent(EntityHandle entity) const noexcept
    {
        return _rootSet.ContainsKey(static_cast<size_t>(entity));
    }

    size_t ComponentBufferMemoryContainer::GetImmutableDataLength() const noexcept
    {
        return _rootSet.Length();
    }

    bool ComponentBufferMemoryContainer::HasUpdateLogic() const noexcept
    {
        return _componentUpdateLogic.has_value();
    }

    bool ComponentBufferMemoryContainer::HasAssignmentLogic() const noexcept
    {
        return _componentAssignmentLogic.has_value();
    }

    SparseSetMemoryContainer::ConstIterator ComponentBufferMemoryContainer::begin() const noexcept
    {
        return _rootSet.cbegin();
    }

    SparseSetMemoryContainer::ConstIterator ComponentBufferMemoryContainer::end() const noexcept
    {
        return _rootSet.cend();
    }
} // namespace NovelRT::Ecs
