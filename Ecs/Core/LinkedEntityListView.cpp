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
        : _catalogue(&catalogue), _currentEntityNode(currentEntityNode), _isEnd(isEnd)
    {
    }

    LinkedEntityListView::ConstIterator::value_type LinkedEntityListView::ConstIterator::operator*() const noexcept
    {
        return _currentEntityNode;
    }

    LinkedEntityListView::ConstIterator& LinkedEntityListView::ConstIterator::operator++() noexcept
    {
        auto view = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();

        Components::LinkedEntityListNodeComponent comp = view.GetComponent(_currentEntityNode);
        if (_catalogue->IsEntityValid(comp.next))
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
        if (_isEnd)
        {
            _isEnd = false;
            return *this;
        }

        auto view = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();

        Components::LinkedEntityListNodeComponent comp = view.GetComponent(_currentEntityNode);
        if (_catalogue->IsEntityValid(comp.previous))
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
        if (_isEnd || other._isEnd)
        {
            return _isEnd && other._isEnd;
        }

        return _catalogue == other._catalogue && _currentEntityNode == other._currentEntityNode;
    }

    [[nodiscard]] bool LinkedEntityListView::ConstIterator::operator!=(const ConstIterator& other) const noexcept
    {
        return !(*this == other);
    }

    EntityHandle LinkedEntityListView::GetHead(Catalogue& catalogue, EntityHandle current)
    {
        auto view = catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>();

        Components::LinkedEntityListNodeComponent comp{};
        EntityHandle head = current;

        // if there isn't anything in the read-only state then this is a new list.
        // We must add it to the virtual state early so the rest of the stuff doesn't
        // explode horribly. - Matt J.
        if (!view.TryGetComponent(head, comp))
        {
            return head;
        }

        while (catalogue.IsEntityValid(comp.previous) && view.HasComponent(comp.previous))
        {
            head = comp.previous;
            comp = view.GetComponent(head);
        }

        return head;
    }

    EntityHandle LinkedEntityListView::GetTail(Catalogue& catalogue, EntityHandle current)
    {
        auto view = catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>();

        Components::LinkedEntityListNodeComponent comp{};
        EntityHandle tail = current;

        // if there isn't anything in the read-only state then this is a new list.
        // We must add it to the virtual state early so the rest of the stuff doesn't
        // explode horribly. - Matt J.
        if (!view.TryGetComponent(tail, comp))
        {
            return tail;
        }

        while (catalogue.IsEntityValid(comp.next) && view.HasComponent(comp.next))
        {
            tail = comp.next;
            comp = view.GetComponent(tail);
        }

        return tail;
    }

    LinkedEntityListView::LinkedEntityListView(EntityHandle currentEntityNode, Catalogue& catalogue)
        : _head(GetHead(catalogue, currentEntityNode)),
          _tail(GetTail(catalogue, currentEntityNode)),
          _virtualStateHead(_head),
          _virtualStateTail(_tail),
          _catalogue(catalogue),
          _isCommitted(false)
    {
        auto view = _catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>();
        Components::LinkedEntityListNodeComponent comp{};

        if (!view.TryGetComponent(_head, comp))
        {
            _virtualState.Insert(_head, comp);
            _cmdList.PushComponentUpdateInstruction(_head, comp);
            return;
        }

        _virtualState.Insert(_head, comp);
        EntityHandle currentNodeHandle = _head;

        while (currentNodeHandle != _tail)
        {
            currentNodeHandle = comp.next;

            if (!view.TryGetComponent(currentNodeHandle, comp))
            {
                throw Exceptions::KeyNotFoundException("No linked entity list exists that contains this EntityHandle.");
            }

            _virtualState.Insert(currentNodeHandle, comp);
            _virtualStateTail = currentNodeHandle;
        }

        if (_virtualStateTail != _tail)
        {
            throw Exceptions::InitialisationFailureException(
                "Failed to correctly initialise the LinkedEntityListView. The list is malformed.");
        }
    }

    LinkedEntityListView::~LinkedEntityListView()
    {
        if (!_isCommitted)
        {
            Commit();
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

    [[nodiscard]] bool LinkedEntityListView::HasSingleNode() const noexcept
    {
        return _virtualStateHead == _virtualStateTail;
    }

    void LinkedEntityListView::AddInsertAtBackInstruction(EntityHandle entity)
    {
        auto oldTailHandle = _virtualStateTail;

        switch (_virtualState.TryInsert(entity, {.previous = oldTailHandle, .next = {}}))
        {
            case SparseSetInsertResult::Inserted:
            {

                auto& oldTailComp = _virtualState[_virtualStateTail];
                oldTailComp.next = entity;

                _cmdList.PushComponentUpdateInstruction(entity, {.previous = oldTailHandle, .next = {}});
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

    void LinkedEntityListView::AddInsertAtFrontInstruction(EntityHandle entity)
    {
        auto oldHeadHandle = _virtualStateHead;

        switch (_virtualState.TryInsert(entity, {.previous = {}, .next = oldHeadHandle}))
        {
            case SparseSetInsertResult::Inserted:
            {
                auto& oldHeadComp = _virtualState[_virtualStateHead];
                oldHeadComp.previous = entity;

                _cmdList.PushComponentUpdateInstruction(entity, {.previous = {}, .next = oldHeadHandle});
                _cmdList.PushComponentUpdateInstruction(oldHeadHandle, oldHeadComp);
                _virtualStateHead = entity;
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
                    "The given node to insert at the head is already part of the linked list.");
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
            throw Exceptions::InvalidOperationException("Cannot remove the last node in the LinkedEntityList.");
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
                _virtualStateTail = existingComp.previous;
            }

            _cmdList.PushComponentUpdateInstruction(existingComp.previous, *existingCompPrevious);
        }
        else
        {
            _virtualStateHead = existingComp.next;
            existingCompNext->previous = {};
            _cmdList.PushComponentUpdateInstruction(existingComp.next, *existingCompNext);
        }

        _cmdList.PushComponentRemovalInstruction(entity);
        _virtualState.Remove(entity);
    }

    void LinkedEntityListView::Commit()
    {
        if (_isCommitted)
        {
            return;
        }

        _catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>().PushExecuteCommandListInstruction(
            _cmdList);

        _isCommitted = true;
    }

    bool LinkedEntityListView::TryGetNewNodeAtBeginning(EntityHandle& outEntity) const noexcept
    {
        if (_head == _virtualStateHead)
        {
            return false;
        }

        outEntity = _virtualStateHead;

        return true;
    }
}
