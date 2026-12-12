#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Components/LinkedEntityListNodeComponent.hpp>

#include <NovelRT/Ecs/EcsUtils.hpp>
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
            EntityId _currentEntityNode{};
            Components::LinkedEntityListNodeComponent _currentComponentNode;
            Catalogue* _catalogue{};

        public:
            using value_type = EntityId;
            using iterator_category = std::bidirectional_iterator_tag;
            using iterator_concept = std::bidirectional_iterator_tag;
            using difference_type = std::ptrdiff_t;
            ConstIterator(EntityId currentEntityNode, Catalogue& catalogue) noexcept;
            ConstIterator() noexcept = default;

            value_type operator*() const noexcept;

            ConstIterator& operator++() noexcept;

            ConstIterator& operator--() noexcept;

            ConstIterator operator--(int) noexcept;

            ConstIterator operator++(int) noexcept;

            [[nodiscard]] EntityId GetCurrentEntityNode() const noexcept;

            [[nodiscard]] Components::LinkedEntityListNodeComponent GetListNode() const noexcept;

            [[nodiscard]] bool operator==(const ConstIterator& other) const noexcept;

            [[nodiscard]] bool operator!=(const ConstIterator& other) const noexcept;
        };

    private:
        EntityId _begin;
        EntityId _end = std::numeric_limits<EntityId>::max();
        EntityId _tail;
        bool _hasBeenCommitted;
        SparseSet<EntityId, Components::LinkedEntityListNodeComponent> _changes;
        std::optional<EntityId> _newTailPostDiff;
        std::optional<EntityId> _newBeginPostDiff;
        Catalogue* _catalogue;

        [[nodiscard]] EntityId& UpdateExistingChangesForAddBeforeOperation(
            EntityId& newNode,
            ConstIterator& nextIt,
            const ComponentView<Components::LinkedEntityListNodeComponent>& nodeView,
            EntityId& existingNextNode);

        [[nodiscard]] EntityId& UpdateExistingChangesForAddAfterOperation(
            EntityId& newNode,
            ConstIterator& previousIt,
            const ComponentView<Components::LinkedEntityListNodeComponent>& nodeView,
            EntityId& existingPreviousNode);

    public:
        LinkedEntityListView(const LinkedEntityListView&) = delete;
        LinkedEntityListView& operator=(const LinkedEntityListView&) = delete;
        LinkedEntityListView(EntityId node, Catalogue& catalogue) noexcept;

        LinkedEntityListView(LinkedEntityListView&& other) noexcept = default;
        LinkedEntityListView& operator=(LinkedEntityListView&& other) noexcept = default;

        ~LinkedEntityListView();

        // NOLINTNEXTLINE - stdlib compatibility
        [[nodiscard]] ConstIterator begin() const noexcept;

        // NOLINTNEXTLINE - stdlib compatibility
        [[nodiscard]] ConstIterator end() const noexcept;

        [[nodiscard]] EntityId operator[](size_t index) const noexcept;

        [[nodiscard]] bool ContainsNode(EntityId target) const noexcept;

        [[nodiscard]] size_t GetLength() const noexcept;

        void AddInsertBeforeIndexInstruction(size_t index, EntityId newNode);
        void AddInsertAfterIndexInstruction(size_t index, EntityId newNode);

        [[nodiscard]] bool TryGetComposedDiffInstruction(
            EntityId node,
            Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept;

        [[nodiscard]] bool TryGetComposedDiffInstructionAtBeginning(
            Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept;

        [[nodiscard]] bool TryGetComposedDiffInstructionAtEnd(
            Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept;

        [[nodiscard]] bool TryGetNewNodeAtBeginning(EntityId& outEntityId) const noexcept;

        [[nodiscard]] bool TryGetNewNodeAtEnd(EntityId& outEntityId) const noexcept;

        [[nodiscard]] EntityId GetOriginalBeginning() const noexcept;

        [[nodiscard]] EntityId GetOriginalEnd() const noexcept;

        void AddInsertAtBackInstruction(EntityId newNode);
        void AddInsertAtFrontInstruction(EntityId newNode);
        void AddRemoveNodeInstruction(EntityId nodeToRemove);
        void ClearAndAddRemoveNodeInstructionForAll();
        void Commit();
    };
}
