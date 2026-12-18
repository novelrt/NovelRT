#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/EcsUtils.hpp>

#include <memory>

namespace NovelRT::Ecs
{
    class ComponentBufferMemoryContainer;
    class SparseSetMemoryContainer;

    class UnsafeComponentView
    {
    private:
        size_t _poolId;
        std::shared_ptr<ComponentBufferMemoryContainer> _memoryContainer;

    public:
        UnsafeComponentView(size_t poolId, std::shared_ptr<ComponentBufferMemoryContainer> memoryContainer) noexcept;

        void PushComponentUpdateInstruction(EntityHandle entity, void* instructionState);

        void PushComponentAssignmentInstruction(EntityHandle entity, const void* instructionState);

        void RemoveComponent(EntityHandle entity);

        [[nodiscard]] ComponentBufferMemoryContainer::ImmutableDataView GetComponent(EntityHandle entity) const;

        [[nodiscard]] ComponentBufferMemoryContainer::ImmutableDataView GetComponentUnsafe(
            EntityHandle entity) const noexcept;

        [[nodiscard]] size_t GetImmutableDataLength() const noexcept;

        [[nodiscard]] SparseSetMemoryContainer::ConstIterator begin() const noexcept;

        [[nodiscard]] SparseSetMemoryContainer::ConstIterator end() const noexcept;
    };
}
