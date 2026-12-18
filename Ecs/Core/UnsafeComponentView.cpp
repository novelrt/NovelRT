// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/ComponentBufferMemoryContainer.hpp>
#include <NovelRT/Ecs/SparseSetMemoryContainer.hpp>
#include <NovelRT/Ecs/UnsafeComponentView.hpp>

#include <memory>
#include <utility>

namespace NovelRT::Ecs
{
    UnsafeComponentView::UnsafeComponentView(size_t poolId,
                                             std::shared_ptr<ComponentBufferMemoryContainer> memoryContainer) noexcept
        : _poolId(poolId), _memoryContainer(std::move(memoryContainer))
    {
    }

    void UnsafeComponentView::PushComponentUpdateInstruction(EntityHandle entity, void* instructionState)
    {
        _memoryContainer->PushComponentUpdateInstruction(_poolId, entity, instructionState);
    }

    void UnsafeComponentView::PushComponentAssignmentInstruction(EntityHandle entity, const void* instructionState)
    {
        _memoryContainer->PushComponentAssignmentInstruction(_poolId, entity, instructionState);
    }

    void UnsafeComponentView::RemoveComponent(EntityHandle entity)
    {
        if (_memoryContainer->HasUpdateLogic())
        {
            _memoryContainer->PushComponentUpdateInstruction(
                _poolId, entity, _memoryContainer->GetDeleteInstructionState().GetDataHandle());
        }
        else
        {
            _memoryContainer->PushComponentAssignmentInstruction(
                _poolId, entity, _memoryContainer->GetDeleteInstructionState().GetDataHandle());
        }
    }

    ComponentBufferMemoryContainer::ImmutableDataView UnsafeComponentView::GetComponent(EntityHandle entity) const
    {
        return _memoryContainer->GetComponent(entity);
    }

    ComponentBufferMemoryContainer::ImmutableDataView UnsafeComponentView::GetComponentUnsafe(
        EntityHandle entity) const noexcept
    {
        return _memoryContainer->GetComponentUnsafe(entity);
    }

    size_t UnsafeComponentView::GetImmutableDataLength() const noexcept
    {
        return _memoryContainer->GetImmutableDataLength();
    }

    SparseSetMemoryContainer::ConstIterator UnsafeComponentView::begin() const noexcept
    {
        return _memoryContainer->begin();
    }

    SparseSetMemoryContainer::ConstIterator UnsafeComponentView::end() const noexcept
    {
        return _memoryContainer->end();
    }
} // namespace NovelRT::Ecs
