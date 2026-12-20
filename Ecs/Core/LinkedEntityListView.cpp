// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Components/LinkedEntityListNodeComponent.hpp>

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/LinkedEntityListView.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Exceptions/KeyNotFoundException.hpp>
#include <NovelRT/Utilities/Macros.hpp>

#include <algorithm>
#include <iterator>

namespace NovelRT::Ecs
{
    static EntityHandle GetHead(Catalogue& catalogue, EntityHandle current)
    {
        auto view = catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>();

        Components::LinkedEntityListNodeComponent comp{};
        EntityHandle head = current;

        do
        {
            if (!view.TryGetComponent(head, comp))
            {
                throw Exceptions::KeyNotFoundException("No linked entity list exists that contains this EntityHandle.");
            }

            head = comp.previous;
            comp = view.GetComponent(head);
        } while (catalogue.IsEntityValid(comp.previous));

        return head;
    }

    static EntityHandle GetTail(Catalogue& catalogue, EntityHandle current)
    {
        auto view = catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>();

        Components::LinkedEntityListNodeComponent comp{};
        EntityHandle tail = current;

        do
        {
            if (!view.TryGetComponent(tail, comp))
            {
                throw Exceptions::KeyNotFoundException("No linked entity list exists that contains this EntityHandle.");
            }

            tail = comp.previous;
            comp = view.GetComponent(tail);
        } while (catalogue.IsEntityValid(comp.next));

        return tail;
    }

    LinkedEntityListView::LinkedEntityListView(EntityHandle currentEntityNode, Catalogue& catalogue)
        : _head(GetHead(catalogue, currentEntityNode)),
          _tail(GetTail(catalogue, currentEntityNode)),
          _catalogue(catalogue)
    {
    }

    [[nodiscard]] LinkedEntityListView::ConstIterator LinkedEntityListView::begin() const noexcept
    {
        return {_head, _catalogue};
    }

    [[nodiscard]] LinkedEntityListView::ConstIterator LinkedEntityListView::end() const noexcept
    {
        return {_tail, _catalogue, true};
    }

    [[nodiscard]] EntityHandle LinkedEntityListView::operator[](size_t index) const noexcept
    {
        auto it = begin();

        std::advance(it, index);

        return *it;
    }

    [[nodiscard]] bool LinkedEntityListView::ContainsNode(EntityHandle target) const noexcept
    {
        return std::find(begin(), end(), target) != end();
    }

    [[nodiscard]] size_t LinkedEntityListView::GetLength() const noexcept
    {
        return size_t(std::distance(begin(), end()));
    }

    LinkedEntityListView::ConstIterator::ConstIterator(EntityHandle currentEntityNode,
                                                       Catalogue& catalogue,
                                                       bool isEnd) noexcept
        : _catalogue(catalogue), _currentEntityNode(currentEntityNode), _isEnd(isEnd)
    {
    }

    LinkedEntityListView::ConstIterator::value_type LinkedEntityListView::ConstIterator::operator*() const noexcept
    {
        return _currentEntityNode;
    }

    LinkedEntityListView::ConstIterator& LinkedEntityListView::ConstIterator::operator++() noexcept
    {
    }

    LinkedEntityListView::ConstIterator& LinkedEntityListView::ConstIterator::operator--() noexcept
    {
    }

    LinkedEntityListView::ConstIterator LinkedEntityListView::ConstIterator::operator--(int) noexcept
    {
    }

    LinkedEntityListView::ConstIterator LinkedEntityListView::ConstIterator::operator++(int) noexcept
    {
    }

    [[nodiscard]] EntityHandle LinkedEntityListView::ConstIterator::GetCurrentEntityNode() const noexcept
    {
    }

    [[nodiscard]] Components::LinkedEntityListNodeComponent LinkedEntityListView::ConstIterator::GetListNode()
        const noexcept
    {
    }

    [[nodiscard]] bool LinkedEntityListView::ConstIterator::operator==(const ConstIterator& other) const noexcept
    {
    }

    [[nodiscard]] bool LinkedEntityListView::ConstIterator::operator!=(const ConstIterator& other) const noexcept
    {
    }
}
