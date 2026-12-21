// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include "NovelRT/Exceptions/InvalidOperationException.hpp"
#include "NovelRT/Exceptions/OutOfMemoryException.hpp"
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
        auto view = _catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>();

        Components::LinkedEntityListNodeComponent comp = view.GetComponent(_currentEntityNode);
        if (_catalogue.IsEntityValid(comp.next))
        {
            _currentEntityNode = comp.next;
        }
        else
        {
            _isEnd = true;
        }

        return *this;
    }

    LinkedEntityListView::ConstIterator& LinkedEntityListView::ConstIterator::operator--() noexcept
    {
        auto view = _catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>();

        Components::LinkedEntityListNodeComponent comp = view.GetComponent(_currentEntityNode);
        if (_catalogue.IsEntityValid(comp.previous))
        {
            _currentEntityNode = comp.previous;
            _isEnd = false;
        }

        return *this;
    }

    LinkedEntityListView::ConstIterator LinkedEntityListView::ConstIterator::operator++(int) noexcept
    {
        auto copy = *this;
        ++(*this);
        return copy;
    }

    LinkedEntityListView::ConstIterator LinkedEntityListView::ConstIterator::operator--(int) noexcept
    {
        auto copy = *this;
        --(*this);
        return copy;
    }

    [[nodiscard]] bool LinkedEntityListView::ConstIterator::operator==(const ConstIterator& other) const noexcept
    {
        return &_catalogue == &other._catalogue && _currentEntityNode == other._currentEntityNode &&
               _isEnd == other._isEnd;
    }

    [[nodiscard]] bool LinkedEntityListView::ConstIterator::operator!=(const ConstIterator& other) const noexcept
    {
        return !(*this == other);
    }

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

    void LinkedEntityListView::InsertAtBackInstruction(EntityHandle entity)
    {
        auto view = _catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>();

        auto [oldTailHandle, oldTailComp] = [&]()
        {
            // if we are already tracking it here, check for a new tail. - Matt J.
            if (_virtualState.ContainsKey(_tail))
            {
                auto* oldTailComp = &_virtualState[_tail];

                EntityHandle currentTailHandle = _tail;
                auto& currentTailComp = oldTailComp;

                while (_virtualState.ContainsKey(currentTailComp->next))
                {
                    currentTailHandle = currentTailComp->next;
                    currentTailComp = &_virtualState[currentTailHandle];
                }

                return std::make_pair(currentTailHandle, currentTailComp);
            }

            // Otherwise, if it isn't tracked, add it here. - Matt J.
            _virtualState.Insert(_tail, view.GetComponent(_tail));

            return std::make_pair(_tail, &_virtualState[_tail]);
        }();

        switch (_virtualState.TryInsert(entity, {.previous = oldTailHandle, .next = {}}))
        {
            case SparseSetInsertResult::Inserted:
            {

                oldTailComp->next = entity;

                _cmdList.PushComponentUpdateInstruction(entity, {.previous = _tail, .next = {}});
                _cmdList.PushComponentUpdateInstruction(oldTailHandle, *oldTailComp);
            }
            break;
            case SparseSetInsertResult::AllocationFailed:
            {
                throw Exceptions::OutOfMemoryException();
            }
            case SparseSetInsertResult::CopyValidationFailed:
            {
                throw Exceptions::InvalidOperationException("Memory block validation failed when attempting to "
                                                            "insert the new node into the virtual list of "
                                                            "the linked entity list.");
            }
            case SparseSetInsertResult::AlreadyExists:
            {
                throw Exceptions::InvalidOperationException(
                    "The given node to insert at the tail is already part of the linked list.");
            }
            break;
            case SparseSetInsertResult::UnknownFailure:
            {
                throw std::runtime_error("Unknown failure occured when attempting to update the virtual state of "
                                         "the linked entity list.");
            }
        }
    }

}
