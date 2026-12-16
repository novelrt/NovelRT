#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Components/LinkedEntityListNodeComponent.hpp>

#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Utilities/Macros.hpp>

#include <limits>
#include <optional>

namespace NovelRT::Ecs
{
    class Catalogue;
    template<typename T>
    class ComponentView;

    class LinkedEntityListView
    {
    public:
        class ConstIterator
        {
        private:
            // I don't like these inlined initialisations but whatever - Matt J.
            Catalogue* _catalogue{};
            EntityHandle _currentEntityNode{};
            Components::LinkedEntityListNodeComponent _currentComponentNode;
            bool _isEnd = true;

        public:
            using value_type = EntityHandle;
            using iterator_category = std::bidirectional_iterator_tag;
            using iterator_concept = std::bidirectional_iterator_tag;
            using difference_type = std::ptrdiff_t;
            ConstIterator(EntityHandle currentEntityNode, Catalogue& catalogue) noexcept;
            ConstIterator() noexcept = default;

            value_type operator*() const noexcept;

            ConstIterator& operator++() noexcept;

            ConstIterator& operator--() noexcept;

            ConstIterator operator--(int) noexcept;

            ConstIterator operator++(int) noexcept;

            [[nodiscard]] EntityHandle GetCurrentEntityNode() const noexcept;

            [[nodiscard]] Components::LinkedEntityListNodeComponent GetListNode() const noexcept;

            [[nodiscard]] bool operator==(const ConstIterator& other) const noexcept;

            [[nodiscard]] bool operator!=(const ConstIterator& other) const noexcept;
        };

    private:
        EntityHandle _begin;
        EntityHandle _end = {0ULL, 0ULL};
        EntityHandle _tail;
        bool _hasBeenCommitted;
        SparseSet<EntityHandle, Components::LinkedEntityListNodeComponent> _changes;
        std::optional<EntityHandle> _newTailPostDiff;
        std::optional<EntityHandle> _newBeginPostDiff;
        Catalogue* _catalogue;

        [[nodiscard]] EntityHandle& UpdateExistingChangesForAddBeforeOperation(
            EntityHandle& newNode,
            ConstIterator& nextIt,
            const ComponentView<Components::LinkedEntityListNodeComponent>& nodeView,
            EntityHandle& existingNextNode);

        [[nodiscard]] EntityHandle& UpdateExistingChangesForAddAfterOperation(
            EntityHandle& newNode,
            ConstIterator& previousIt,
            const ComponentView<Components::LinkedEntityListNodeComponent>& nodeView,
            EntityHandle& existingPreviousNode);

    public:
        LinkedEntityListView(const LinkedEntityListView&) = delete;
        LinkedEntityListView& operator=(const LinkedEntityListView&) = delete;
        LinkedEntityListView(EntityHandle node, Catalogue& catalogue) noexcept;

        LinkedEntityListView(LinkedEntityListView&& other) noexcept = default;
        LinkedEntityListView& operator=(LinkedEntityListView&& other) noexcept = default;

        ~LinkedEntityListView();

        // NOLINTNEXTLINE - stdlib compatibility
        [[nodiscard]] ConstIterator begin() const noexcept;

        // NOLINTNEXTLINE - stdlib compatibility
        [[nodiscard]] ConstIterator end() const noexcept;

        [[nodiscard]] EntityHandle operator[](size_t index) const noexcept;

        [[nodiscard]] bool ContainsNode(EntityHandle target) const noexcept;

        [[nodiscard]] size_t GetLength() const noexcept;

        void AddInsertBeforeIndexInstruction(size_t index, EntityHandle newNode);
        void AddInsertAfterIndexInstruction(size_t index, EntityHandle newNode);

        [[nodiscard]] bool TryGetComposedDiffInstruction(
            EntityHandle node,
            Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept;

        [[nodiscard]] bool TryGetComposedDiffInstructionAtBeginning(
            Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept;

        [[nodiscard]] bool TryGetComposedDiffInstructionAtEnd(
            Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept;

        [[nodiscard]] bool TryGetNewNodeAtBeginning(EntityHandle& outEntityHandle) const noexcept;

        [[nodiscard]] bool TryGetNewNodeAtEnd(EntityHandle& outEntityHandle) const noexcept;

        [[nodiscard]] EntityHandle GetOriginalBeginning() const noexcept;

        [[nodiscard]] EntityHandle GetOriginalEnd() const noexcept;

        void AddInsertAtBackInstruction(EntityHandle newNode);
        void AddInsertAtFrontInstruction(EntityHandle newNode);
        void AddRemoveNodeInstruction(EntityHandle nodeToRemove);
        void ClearAndAddRemoveNodeInstructionForAll();
        void Commit();
    };
}
