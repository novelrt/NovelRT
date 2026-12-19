#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/SparseSetMemoryContainer.hpp>
#include <NovelRT/Utilities/Memory.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <variant>
#include <vector>

namespace NovelRT::Ecs
{
    class ComponentBufferMemoryContainer : public std::enable_shared_from_this<ComponentBufferMemoryContainer>
    {
    private:

        struct UpdateInstruction { EntityHandle entity; const void* data; };
        struct AssignInstruction { EntityHandle entity; const void* data; };
        struct RemoveInstruction { EntityHandle entity; };


        using Instruction = std::variant<UpdateInstruction, AssignInstruction, RemoveInstruction>;

        SparseSetMemoryContainer _rootSet;
        std::vector<std::vector<Instruction>> _instructions;
        size_t _sizeOfDataTypeInBytes;
        std::optional<std::function<void(void*, const void*, size_t)>> _componentUpdateLogic;
        std::optional<std::function<void(void*, const void*, size_t)>> _componentAssignmentLogic;
        std::function<bool(const void*, const void*)> _componentComparatorLogic;
        std::string _serialisedTypeName;

    public:
        class ImmutableDataView
        {
        private:
            const void* _data;
            size_t _sizeOfObject;

        public:
            explicit ImmutableDataView(const void* data, size_t sizeOfObject) noexcept
                : _data(data), _sizeOfObject(sizeOfObject)
            {
            }

            inline void CopyDataFromLocation(void* outputLocation) const noexcept
            {
                NovelRT::Utilities::Span<const std::byte> source{static_cast<const std::byte*>(_data), _sizeOfObject};
                NovelRT::Utilities::Span<std::byte> destination{static_cast<std::byte*>(outputLocation), _sizeOfObject};
                NovelRT::Utilities::Memory::Copy(source, destination);
            }

            [[nodiscard]] inline const void* GetDataHandle() const noexcept
            {
                return _data;
            }
        };

        ComponentBufferMemoryContainer(
            size_t poolSize,
            size_t sizeOfDataTypeInBytes,
            std::function<bool(const void*, const void*)> componentComparatorLogic,
            std::optional<std::function<void(void*, const void*, size_t)>> componentUpdateLogic,
            std::optional<std::function<void(void*, const void*, size_t)>> componentAssignmentLogic,
            std::string serialisedTypeName);

        void PrepContainerForFrame(const std::vector<EntityHandle>& destroyedEntities) noexcept;

        void PushComponentRemovalInstruction(size_t poolId, EntityHandle entity);

        void PushComponentUpdateInstruction(size_t poolId, EntityHandle entity, const void* componentData);

        void PushComponentAssignmentInstruction(size_t poolId, EntityHandle entity, const void* componentData);

        [[nodiscard]] ImmutableDataView GetComponent(EntityHandle entity) const;
        [[nodiscard]] ImmutableDataView GetComponentUnsafe(EntityHandle entity) const noexcept;

        [[nodiscard]] bool HasComponent(EntityHandle entity) const noexcept;

        [[nodiscard]] size_t GetImmutableDataLength() const noexcept;

        [[nodiscard]] inline const std::string& GetSerialisedTypeName() const noexcept
        {
            return _serialisedTypeName;
        }

        [[nodiscard]] inline const SparseSetMemoryContainer& GetReadOnlyContainer() const noexcept
        {
            return _rootSet;
        }

        [[nodiscard]] inline size_t GetSizeOfDataTypeInBytes() const noexcept
        {
            return _sizeOfDataTypeInBytes;
        }

        [[nodiscard]] bool HasUpdateLogic() const noexcept;

        [[nodiscard]] bool HasAssignmentLogic() const noexcept;

        [[nodiscard]] SparseSetMemoryContainer::ConstIterator begin() const noexcept;

        [[nodiscard]] SparseSetMemoryContainer::ConstIterator end() const noexcept;
    };
}
