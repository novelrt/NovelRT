#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Components/LinkedEntityListNodeComponent.hpp>

#include <NovelRT/Ecs/CommandList.hpp>
#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Utilities/Macros.hpp>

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
            friend class LinkedEntityListView;

        private:
            Catalogue& _catalogue;
            EntityHandle _currentEntityNode;
            bool _isEnd;

            ConstIterator(EntityHandle currentEntityNode, Catalogue& catalogue, bool isEnd = false) noexcept;

        public:
            using difference_type = std::ptrdiff_t;
            using value_type = EntityHandle;
            using reference = value_type&;
            using iterator_category = std::bidirectional_iterator_tag;
            using iterator_concept = std::bidirectional_iterator_tag;

            value_type operator*() const noexcept;

            ConstIterator& operator++() noexcept;

            ConstIterator& operator--() noexcept;

            ConstIterator operator--(int) noexcept;

            ConstIterator operator++(int) noexcept;

            [[nodiscard]] bool operator==(const ConstIterator& other) const noexcept;

            [[nodiscard]] bool operator!=(const ConstIterator& other) const noexcept;
        };

    private:
        SparseSet<EntityHandle, Components::LinkedEntityListNodeComponent> _virtualState;
        CommandList<EntityHandle, Components::LinkedEntityListNodeComponent> _cmdList;
        EntityHandle _head;
        EntityHandle _tail;
        EntityHandle _virtualStateHead;
        EntityHandle _virtualStateTail;
        Catalogue& _catalogue;
        bool _isCommitted;

        [[nodiscard]] EntityHandle GetHead(Catalogue& catalogue, EntityHandle current);
        [[nodiscard]] EntityHandle GetTail(Catalogue& catalogue, EntityHandle current);

    public:
        explicit LinkedEntityListView(EntityHandle currentEntityNode, Catalogue& catalogue);

        LinkedEntityListView(const LinkedEntityListView&) = delete;
        LinkedEntityListView& operator=(const LinkedEntityListView&) = delete;

        LinkedEntityListView(LinkedEntityListView&& other) noexcept = default;
        LinkedEntityListView& operator=(LinkedEntityListView&& other) noexcept = delete;

        ~LinkedEntityListView();

        // NOLINTNEXTLINE - stdlib compatibility
        [[nodiscard]] ConstIterator begin() const noexcept;

        // NOLINTNEXTLINE - stdlib compatibility
        [[nodiscard]] ConstIterator end() const noexcept;

        [[nodiscard]] EntityHandle operator[](size_t index) const noexcept;

        [[nodiscard]] bool ContainsNode(EntityHandle target) const noexcept;

        [[nodiscard]] size_t GetLength() const noexcept;
        [[nodiscard]] bool HasSingleNode() const noexcept;

        void AddInsertAtBackInstruction(EntityHandle entity);
        void AddInsertAtFrontInstruction(EntityHandle entity);
        void AddRemoveNodeInstruction(EntityHandle entity);

        void Commit();

        [[nodiscard]] bool TryGetNewNodeAtBeginning(EntityHandle& outEntity) const noexcept;
    };
}
