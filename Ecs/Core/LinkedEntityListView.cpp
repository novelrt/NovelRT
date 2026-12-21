// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include "NovelRT/Exceptions/InitialisationFailureException.hpp"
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
          _virtualStateHead(_head),
          _virtualStateTail(_tail),
          _catalogue(catalogue)
    {
        auto view = _catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>();

        Components::LinkedEntityListNodeComponent comp = view.GetComponent(_head);
        EntityHandle currentNodeHandle = _head;

        while (catalogue.IsEntityValid(comp.next))
        {
            currentNodeHandle = comp.next;

            if (!view.TryGetComponent(currentNodeHandle, comp))
            {
                throw Exceptions::KeyNotFoundException("No linked entity list exists that contains this EntityHandle.");
            }

            _virtualStateTail = currentNodeHandle;
        }

        if (_virtualStateTail != _tail)
        {
            throw Exceptions::InitialisationFailureException(
                "Failed to correctly initialise the LinkedEntityListView. The list is malformed.");
        }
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

    void LinkedEntityListView::AddInsertAtBackInstruction(EntityHandle entity)
    {
        auto oldTailHandle = _virtualStateTail;
        auto& oldTailComp = _virtualState[_virtualStateTail];

        switch (_virtualState.TryInsert(entity, {.previous = oldTailHandle, .next = {}}))
        {
            case SparseSetInsertResult::Inserted:
            {

                oldTailComp.next = entity;

                _cmdList.PushComponentUpdateInstruction(entity, {.previous = _tail, .next = {}});
                _cmdList.PushComponentUpdateInstruction(oldTailHandle, oldTailComp);
                _virtualStateTail = entity;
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

    void LinkedEntityListView::AddRemoveNodeInstruction(EntityHandle entity)
    {
        if (!_virtualState.ContainsKey(entity))
        {
            throw Exceptions::KeyNotFoundException("The given entity is not present in the linked list.");
        }

        auto& existingComp = _virtualState[entity];

        Components::LinkedEntityListNodeComponent* existingCompPrevious = nullptr;
        Components::LinkedEntityListNodeComponent* existingCompNext = nullptr;

        if (_virtualState.ContainsKey(existingComp.previous))
        {
            existingCompPrevious = &_virtualState[existingComp.previous];
        }

        if (_virtualState.ContainsKey(existingComp.next))
        {
            existingCompNext = &_virtualState[existingComp.next];
        }

        if (existingCompPrevious == nullptr && existingCompNext == nullptr)
        {
            // How did you get here? - Matt J.
            throw Exceptions::InvalidOperationException("The LinkedEntityList is malformed.");
        }

        if (existingCompPrevious != nullptr)
        {
            if (existingCompNext != nullptr)
            {
                existingCompPrevious->next = existingComp.next;
                existingCompNext->previous = existingComp.previous;

                _cmdList.PushComponentUpdateInstruction(existingComp.next, *existingCompNext);
            }
            else
            {
                existingCompPrevious->next = {};
            }

            _cmdList.PushComponentUpdateInstruction(existingComp.previous, *existingCompPrevious);
        }

        _cmdList.PushComponentRemovalInstruction(entity);
        _virtualState.Remove(entity);
    }

    void LinkedEntityListView::Commit()
    {
        _catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>().PushExecuteCommandListInstruction(
            _cmdList);
    }
}
