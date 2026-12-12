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
#include <limits>

namespace NovelRT::Ecs
{
    EntityHandle& LinkedEntityListView::UpdateExistingChangesForAddBeforeOperation(
        EntityHandle& newNode,
        LinkedEntityListView::ConstIterator& nextIt,
        const ComponentView<Components::LinkedEntityListNodeComponent>& nodeView,
        EntityHandle& existingNextNode)
    {
        auto nextDiffInstruction = _changes[existingNextNode.Id];

        while (nextIt != begin() && nextDiffInstruction == nodeView.GetDeleteInstructionState())
        {
            nextIt--;
            existingNextNode = nextIt.GetCurrentEntityNode();

            if (_changes.ContainsKey(existingNextNode.Id))
            {
                nextDiffInstruction = _changes[existingNextNode.Id];
                continue;
            }

            break;
        }

        Components::LinkedEntityListNodeComponent finalDiffInstructionForNext{};

        if (_changes.ContainsKey(existingNextNode.Id))
        {
            finalDiffInstructionForNext = _changes[existingNextNode.Id];
        }
        else if (!nodeView.TryGetComponent(existingNextNode, finalDiffInstructionForNext))
        {
            finalDiffInstructionForNext = nodeView.GetDeleteInstructionState();
        }

        auto previousIt = begin();
        auto existingPreviousNode = previousIt.GetCurrentEntityNode();

        while (existingPreviousNode.Id != finalDiffInstructionForNext.previous && previousIt != end())
        {
            previousIt++;
            existingPreviousNode = previousIt.GetCurrentEntityNode();
        }

        if (_changes.ContainsKey(existingPreviousNode.Id))
        {
            auto previousDiffInstruction = _changes[existingPreviousNode.Id];

            while (previousIt != end() && previousDiffInstruction == nodeView.GetDeleteInstructionState())
            {
                previousIt++;
                existingPreviousNode = previousIt.GetCurrentEntityNode();

                if (_changes.ContainsKey(existingPreviousNode.Id))
                {
                    previousDiffInstruction = _changes[existingPreviousNode.Id];
                    continue;
                }

                break;
            }
        }

        Components::LinkedEntityListNodeComponent finalDiffInstructionForPrevious{};

        if (_changes.ContainsKey(existingPreviousNode.Id))
        {
            finalDiffInstructionForPrevious = _changes[existingPreviousNode.Id];
        }
        else if (!nodeView.TryGetComponent(existingPreviousNode, finalDiffInstructionForPrevious))
        {
            finalDiffInstructionForPrevious = nodeView.GetDeleteInstructionState();
        }

        bool hasPrevious = finalDiffInstructionForPrevious != nodeView.GetDeleteInstructionState();
        bool hasNext = finalDiffInstructionForNext != nodeView.GetDeleteInstructionState();

        if (hasPrevious)
        {
            finalDiffInstructionForNext.next = newNode.Id;

            if (_changes.ContainsKey(existingNextNode.Id))
            {
                _changes.Insert(existingNextNode.Id, finalDiffInstructionForNext);
            }
            else
            {
                _changes[existingNextNode.Id] = finalDiffInstructionForNext;
            }
        }

        if (hasNext)
        {
            finalDiffInstructionForNext.previous = newNode.Id;

            if (_changes.ContainsKey(existingNextNode.Id))
            {
                _changes.Insert(existingNextNode.Id, finalDiffInstructionForNext);

                if ((_newBeginPostDiff.has_value() && existingNextNode == _newBeginPostDiff.value()) ||
                    _begin == existingNextNode)
                {
                    _newTailPostDiff = newNode;
                }
            }
            else
            {
                _changes[existingNextNode.Id] = finalDiffInstructionForNext;

                if (_begin == existingNextNode)
                {
                    _newTailPostDiff = newNode;
                }
            }
        }

        _changes.Insert(newNode.Id,
                        Components::LinkedEntityListNodeComponent{
                            .IsValid = true,
                            .previous = hasPrevious ? existingNextNode.Id : std::numeric_limits<EntityId>::max(),
                            .next = hasNext ? existingNextNode.Id : EntityId(std::numeric_limits<EntityId>::max())});

        return existingNextNode;
    }

    EntityHandle& LinkedEntityListView::UpdateExistingChangesForAddAfterOperation(
        EntityHandle& newNode,
        LinkedEntityListView::ConstIterator& previousIt,
        const ComponentView<Components::LinkedEntityListNodeComponent>& nodeView,
        EntityHandle& existingPreviousNode)
    {
        auto previousDiffInstruction = _changes[existingPreviousNode.Id];

        while (previousIt != begin() && previousDiffInstruction == nodeView.GetDeleteInstructionState())
        {
            --previousIt;
            existingPreviousNode = previousIt.GetCurrentEntityNode();

            if (_changes.ContainsKey(existingPreviousNode.Id))
            {
                previousDiffInstruction = _changes[existingPreviousNode.Id];
                continue;
            }

            break;
        }

        Components::LinkedEntityListNodeComponent finalDiffInstructionForPrevious{};

        if (_changes.ContainsKey(existingPreviousNode.Id))
        {
            finalDiffInstructionForPrevious = _changes[existingPreviousNode.Id];
        }
        else if (!nodeView.TryGetComponent(existingPreviousNode, finalDiffInstructionForPrevious))
        {
            finalDiffInstructionForPrevious = nodeView.GetDeleteInstructionState();
        }

        auto nextIt = begin();
        auto existingNextNode = nextIt.GetCurrentEntityNode();

        while (nextIt != end() && existingNextNode.Id != finalDiffInstructionForPrevious.next)
        {
            ++nextIt;
            existingNextNode = nextIt.GetCurrentEntityNode();
        }

        if (_changes.ContainsKey(existingNextNode.Id))
        {
            auto nextDiffInstruction = _changes[existingNextNode.Id];

            while (nextIt != end() && nextDiffInstruction == nodeView.GetDeleteInstructionState())
            {
                ++nextIt;
                existingNextNode = nextIt.GetCurrentEntityNode();

                if (_changes.ContainsKey(existingNextNode.Id))
                {
                    nextDiffInstruction = _changes[existingNextNode.Id];
                    continue;
                }

                break;
            }
        }

        Components::LinkedEntityListNodeComponent finalDiffInstructionForNext{};

        if (_changes.ContainsKey(existingNextNode.Id))
        {
            finalDiffInstructionForNext = _changes[existingNextNode.Id];
        }
        else if (!nodeView.TryGetComponent(existingNextNode, finalDiffInstructionForNext))
        {
            finalDiffInstructionForNext = nodeView.GetDeleteInstructionState();
        }

        bool hasPrevious = finalDiffInstructionForPrevious != nodeView.GetDeleteInstructionState();
        bool hasNext = finalDiffInstructionForNext != nodeView.GetDeleteInstructionState();

        if (hasPrevious)
        {
            finalDiffInstructionForPrevious.next = newNode.Id;

            if (_changes.ContainsKey(existingPreviousNode.Id))
            {
                _changes.Insert(existingPreviousNode.Id, finalDiffInstructionForPrevious);

                if ((_newTailPostDiff.has_value() && existingPreviousNode == _newTailPostDiff.value()) ||
                    _tail == existingPreviousNode)
                {
                    _newTailPostDiff = newNode;
                }
            }
            else
            {
                _changes[existingPreviousNode.Id] = finalDiffInstructionForPrevious;

                if (_tail == existingPreviousNode)
                {
                    _newTailPostDiff = newNode;
                }
            }
        }

        if (hasNext)
        {
            finalDiffInstructionForNext.previous = newNode.Id;

            if (_changes.ContainsKey(existingNextNode.Id))
            {
                _changes.Insert(existingNextNode.Id, finalDiffInstructionForNext);
            }
            else
            {
                _changes[existingNextNode.Id] = finalDiffInstructionForNext;
            }
        }

        _changes.Insert(
            newNode.Id,
            Components::LinkedEntityListNodeComponent{
                .IsValid = true,
                .previous = hasPrevious ? existingPreviousNode.Id : EntityId(std::numeric_limits<EntityId>::max()),
                .next = hasNext ? existingNextNode.Id : EntityId(std::numeric_limits<EntityId>::max())});

        return existingPreviousNode;
    }

    LinkedEntityListView::LinkedEntityListView(EntityId node, Catalogue& catalogue) noexcept
        : _begin(node), _tail(_end), _hasBeenCommitted(false), _changes{}, _catalogue(&catalogue)
    {
        if (_begin.Id == std::numeric_limits<EntityId>::max())
        {
            return;
        }

        auto view = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();
        Components::LinkedEntityListNodeComponent currentBeginComponent{};

        if (!view.TryGetComponent(_begin, currentBeginComponent))
        {
            _changes.Insert(_begin.Id, Components::LinkedEntityListNodeComponent{});
        }
        else
        {
            while (currentBeginComponent.previous != std::numeric_limits<EntityId>::max())
            {
                _begin = _catalogue->GetEntityHandleForAllocated(currentBeginComponent.previous);
                currentBeginComponent = view.GetComponentUnsafe(_begin);
            }

            currentBeginComponent = view.GetComponentUnsafe(_begin);
            if (currentBeginComponent.next != std::numeric_limits<EntityId>::max())
            {
                _tail = _catalogue->GetEntityHandleForAllocated(currentBeginComponent.next);
                auto currentEndComponent = view.GetComponentUnsafe(currentBeginComponent.next);

                while (currentEndComponent.next != std::numeric_limits<EntityId>::max())
                {
                    _tail = _catalogue->GetEntityHandleForAllocated(currentEndComponent.next);
                    currentEndComponent = view.GetComponentUnsafe(currentEndComponent.next);
                }
            }
        }
    }

    LinkedEntityListView::~LinkedEntityListView()
    {
        if (!_hasBeenCommitted)
        {
            Commit();
        }
    }

    [[nodiscard]] LinkedEntityListView::ConstIterator LinkedEntityListView::begin() const noexcept
    {
        return {_begin, *_catalogue};
    }

    [[nodiscard]] LinkedEntityListView::ConstIterator LinkedEntityListView::end() const noexcept
    {
        auto iterator = ConstIterator{_tail == _end ? _begin : _tail, *_catalogue};

        if (iterator.GetCurrentEntityNode() != _end)
        {
            ++iterator;
        }

        return iterator;
    }

    [[nodiscard]] EntityHandle LinkedEntityListView::operator[](size_t index) const noexcept
    {
        auto it = begin();
        for (size_t i = 0; i < index; i++)
        {
            it++;
        }

        return it.GetCurrentEntityNode();
    }

    [[nodiscard]] bool LinkedEntityListView::ContainsNode(EntityHandle target) const noexcept
    {

        static_assert(std::ranges::range<decltype(*this)>);
        static_assert(std::ranges::bidirectional_range<decltype(*this)>);
        using Iterator = decltype(begin());

        static_assert(std::input_or_output_iterator<Iterator>);
        static_assert(std::indirectly_readable<Iterator>);
        static_assert(std::bidirectional_iterator<Iterator>);
        return std::ranges::any_of(*this, [&](auto&& node) { return node == target; });
    }

    [[nodiscard]] size_t LinkedEntityListView::GetLength() const noexcept
    {
        size_t returnCount = 0;

        for (auto&& item : *this)
        {
            unused(item);
            returnCount++;
        }

        return returnCount;
    }

    void LinkedEntityListView::AddInsertBeforeIndexInstruction(size_t index, EntityHandle newNode)
    {
        if (index >= GetLength())
        {
            throw std::out_of_range("The specified index was out of range of the linked entity list.");
        }

        auto nextIt = begin();

        for (size_t i = 0; i < index; i++)
        {
            nextIt++;
        }

        auto nodeView = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();
        auto existingPreviousNode = nextIt.GetCurrentEntityNode();

        if (_changes.ContainsKey(existingPreviousNode.Id) || _changes.ContainsKey(nextIt.GetListNode().previous))
        {
            existingPreviousNode =
                UpdateExistingChangesForAddBeforeOperation(newNode, nextIt, nodeView, existingPreviousNode);
        }
        else
        {
            constexpr auto max = std::numeric_limits<EntityId>::max();

            auto nextNodeComponent = nextIt.GetListNode();
            auto nextEntityId = nextIt.GetCurrentEntityNode();
            auto previousEntityId = nextNodeComponent.previous;

            Components::LinkedEntityListNodeComponent newInstruction{
                .IsValid = true, .previous = previousEntityId, .next = nextEntityId.Id};

            _changes.Insert(newNode.Id, newInstruction);

            if (previousEntityId != max)
            {
                auto previousNodeComponent = nodeView.GetComponentUnsafe(previousEntityId);
                previousNodeComponent.next = newNode.Id;
                _changes.Insert(previousEntityId, previousNodeComponent);
            }

            if (nextEntityId.Id != max)
            {
                nextNodeComponent.previous = newNode.Id;
                _changes.Insert(nextEntityId.Id, nextNodeComponent);
            }
        }

        if (_newTailPostDiff.has_value() && _newTailPostDiff.value() == existingPreviousNode)
        {
            _newTailPostDiff = newNode;
        }
    }

    void LinkedEntityListView::AddInsertAfterIndexInstruction(size_t index, EntityHandle newNode)
    {
        if (index >= GetLength())
        {
            throw std::out_of_range("The specified index was out of range of the linked entity list.");
        }

        auto previousIt = begin();

        for (size_t i = 0; i < index; i++)
        {
            previousIt++;
        }

        auto nodeView = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();
        auto existingPreviousNode = previousIt.GetCurrentEntityNode();

        if (_changes.ContainsKey(existingPreviousNode.Id) || _changes.ContainsKey(previousIt.GetListNode().next))
        {
            existingPreviousNode =
                UpdateExistingChangesForAddAfterOperation(newNode, previousIt, nodeView, existingPreviousNode);
        }
        else
        {
            auto max = std::numeric_limits<EntityId>::max();
            auto previousNodeComponent = previousIt.GetListNode();
            auto previousEntityId = previousIt.GetCurrentEntityNode();
            previousIt++;
            auto nextNodeComponent = previousIt.GetListNode();
            auto nextEntityId = previousIt.GetCurrentEntityNode();

            Components::LinkedEntityListNodeComponent newInstruction{
                .IsValid = true, .previous = previousEntityId.Id, .next = nextEntityId.Id};
            _changes.Insert(newNode.Id, newInstruction);

            previousNodeComponent.next = newNode.Id;
            nextNodeComponent.previous = newNode.Id;

            if (previousEntityId.Id != max)
            {
                _changes.Insert(previousEntityId.Id, previousNodeComponent);
            }

            if (nextEntityId.Id != max)
            {
                _changes.Insert(nextEntityId.Id, nextNodeComponent);
            }
        }

        if (_newTailPostDiff.has_value() && _newTailPostDiff.value() == existingPreviousNode)
        {
            _newTailPostDiff = newNode;
        }
    }

    [[nodiscard]] bool LinkedEntityListView::TryGetComposedDiffInstruction(
        EntityHandle node,
        Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept
    {
        if (_changes.ContainsKey(node.Id))
        {
            outNodeComponent = _changes[node.Id];
            return true;
        }

        return false;
    }

    [[nodiscard]] bool LinkedEntityListView::TryGetComposedDiffInstructionAtBeginning(
        Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept
    {
        if (_newBeginPostDiff.has_value())
        {
            outNodeComponent = _changes[_newBeginPostDiff.value().Id];
            return true;
        }

        return false;
    }

    [[nodiscard]] bool LinkedEntityListView::TryGetComposedDiffInstructionAtEnd(
        Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept
    {
        if (_newTailPostDiff.has_value() && _newTailPostDiff.value().Id != std::numeric_limits<EntityId>::max())
        {
            outNodeComponent = _changes[_newTailPostDiff.value().Id];
            return true;
        }

        return false;
    }

    [[nodiscard]] bool LinkedEntityListView::TryGetNewNodeAtBeginning(EntityId& outEntityId) const noexcept
    {
        if (_newBeginPostDiff.has_value())
        {
            outEntityId = _newBeginPostDiff.value().Id;
            return true;
        }

        return false;
    }

    [[nodiscard]] bool LinkedEntityListView::TryGetNewNodeAtEnd(EntityId& outEntityId) const noexcept
    {
        if (_newTailPostDiff.has_value())
        {
            outEntityId = _newTailPostDiff.value().Id;
            return true;
        }

        return false;
    }

    [[nodiscard]] EntityHandle LinkedEntityListView::GetOriginalBeginning() const noexcept
    {
        return _begin;
    }

    [[nodiscard]] EntityHandle LinkedEntityListView::GetOriginalEnd() const noexcept
    {
        if (_tail.Id == std::numeric_limits<EntityId>::max())
        {
            return _begin;
        }
        else
        {
            return _tail;
        }
    }

    void LinkedEntityListView::AddInsertAtBackInstruction(EntityHandle newNode)
    {
        auto nodeView = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();

        if (_newTailPostDiff.has_value() && _newTailPostDiff.value().Id != std::numeric_limits<EntityId>::max())
        {
            auto& tailDiffComponent = _changes[_newTailPostDiff.value().Id];
            tailDiffComponent.next = newNode.Id;
            Components::LinkedEntityListNodeComponent newTailComponent{};
            newTailComponent.previous = _newTailPostDiff.value().Id;
            _newTailPostDiff = newNode;
            _changes.Insert(newNode.Id, newTailComponent);
        }
        else
        {
            EntityId finalPrevious = 0;

            if (_newTailPostDiff.has_value() && _newTailPostDiff.value().Id == std::numeric_limits<EntityId>::max())
            {
                finalPrevious = std::numeric_limits<EntityId>::max();
                _newBeginPostDiff = newNode;
            }
            else if (_tail.Id != std::numeric_limits<EntityId>::max())
            {
                auto last = nodeView.GetComponentUnsafe(_tail);
                last.next = newNode.Id;
                _changes.Insert(_tail.Id, last);
                finalPrevious = _tail.Id;
            }
            else if (_newBeginPostDiff.has_value() &&
                     _newBeginPostDiff.value().Id != std::numeric_limits<EntityId>::max())
            {
                auto& newBeginComponent = _changes[_newBeginPostDiff.value().Id];
                newBeginComponent.next = newNode.Id;
                finalPrevious = _newBeginPostDiff.value().Id;
            }
            else if (_changes.ContainsKey(_begin.Id))
            {
                auto& beginComponent = _changes[_begin.Id];

                if (beginComponent != nodeView.GetDeleteInstructionState())
                {
                    beginComponent.next = newNode.Id;
                    finalPrevious = _begin.Id;
                }
                else
                {
                    finalPrevious = std::numeric_limits<EntityId>::max();
                }
            }
            else
            {
                auto beginComponentDiff = nodeView.GetComponentUnsafe(_begin);
                beginComponentDiff.next = newNode.Id;
                _changes.Insert(_begin.Id, beginComponentDiff);
                finalPrevious = _begin.Id;
            }

            _newTailPostDiff = newNode;
            _changes.Insert(newNode.Id,
                            Components::LinkedEntityListNodeComponent{.IsValid = true,
                                                                      .previous = finalPrevious,
                                                                      .next = std::numeric_limits<EntityId>::max()});
        }
    }

    void LinkedEntityListView::AddInsertAtFrontInstruction(EntityHandle newNode)
    {
        auto nodeView = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();
        auto insertNode = [&](const Components::LinkedEntityListNodeComponent& component)
        {
            if (_changes.ContainsKey(newNode.Id) && _changes[newNode.Id] == nodeView.GetDeleteInstructionState())
            {
                _changes[newNode.Id] = component;
            }
            else
            {
                _changes.Insert(newNode.Id, component);
            }
        };

        if (_newBeginPostDiff.has_value() && _newBeginPostDiff.value().Id != std::numeric_limits<EntityId>::max())
        {
            auto& beginDiffComponent = _changes[_newBeginPostDiff.value().Id];
            beginDiffComponent.previous = newNode.Id;
            Components::LinkedEntityListNodeComponent newBeginComponent{};
            newBeginComponent.next = _newBeginPostDiff.value().Id;
            _newBeginPostDiff = newNode;
            insertNode(newBeginComponent);
        }
        else
        {
            EntityId finalNext = 0;

            if (_changes.ContainsKey(_begin.Id))
            {
                auto& beginComponent = _changes[_begin.Id];

                if (beginComponent != nodeView.GetDeleteInstructionState())
                {
                    beginComponent.previous = newNode.Id;
                    finalNext = _begin.Id;
                }
                else
                {
                    finalNext = std::numeric_limits<EntityId>::max();
                }
            }
            else
            {
                auto beginComponentDiff = nodeView.GetComponentUnsafe(_begin);
                beginComponentDiff.previous = newNode.Id;
                _changes.Insert(_begin.Id, beginComponentDiff);
                finalNext = _begin.Id;
            }

            _newBeginPostDiff = newNode;
            if (finalNext == std::numeric_limits<EntityId>::max())
            {
                _newTailPostDiff = newNode;
            }
            insertNode(Components::LinkedEntityListNodeComponent{
                .IsValid = true, .previous = std::numeric_limits<EntityId>::max(), .next = finalNext});
        }
    }

    void LinkedEntityListView::AddRemoveNodeInstruction(EntityHandle nodeToRemove)
    {
        using Node = Components::LinkedEntityListNodeComponent;

        constexpr auto invalid = std::numeric_limits<EntityId>::max();

        auto nodeView = _catalogue->GetComponentView<Node>();
        const auto deletionState = nodeView.GetDeleteInstructionState();

        auto getNode = [&](EntityHandle id) -> Node
        {
            if (_changes.ContainsKey(id.Id))
            {
                return _changes[id.Id];
            }

            return nodeView.GetComponentUnsafe(id);
        };

        auto setNode = [&](EntityHandle id, const Node& component)
        {
            if (_changes.ContainsKey(id.Id))
            {
                _changes[id.Id] = component;
            }
            else
            {
                _changes.Insert(id.Id, component);
            }
        };

        if (!_changes.ContainsKey(nodeToRemove.Id) &&
            (!nodeView.HasComponent(nodeToRemove) || !ContainsNode(nodeToRemove)))
        {
            throw Exceptions::KeyNotFoundException();
        }

        const auto component = getNode(nodeToRemove);

        if (component == deletionState)
        {
            throw Exceptions::KeyNotFoundException();
        }

        if (component.previous != invalid)
        {
            auto handle = _catalogue->GetEntityHandleForAllocated(component.previous);
            auto previous = getNode(handle);
            previous.next = component.next;

            setNode(_catalogue->GetEntityHandleForAllocated(component.previous), previous);
        }

        if (component.next != invalid)
        {
            auto next = getNode(_catalogue->GetEntityHandleForAllocated(component.next));
            next.previous = component.previous;

            setNode(_catalogue->GetEntityHandleForAllocated(component.next), next);
        }

        if (nodeToRemove == _newBeginPostDiff.value_or(_begin))
        {
            _newBeginPostDiff =
                component.next == invalid ? _end : _catalogue->GetEntityHandleForAllocated(component.next);
        }

        if (nodeToRemove == _newTailPostDiff.value_or(_tail.Id == invalid ? _begin : _tail))
        {
            _newTailPostDiff =
                component.previous == invalid ? _end : _catalogue->GetEntityHandleForAllocated(component.previous);
        }

        setNode(nodeToRemove, deletionState);
    }

    void LinkedEntityListView::ClearAndAddRemoveNodeInstructionForAll()
    {
        _newBeginPostDiff.reset();
        _newTailPostDiff.reset();
        _changes.Clear();

        for (auto&& entity : *this)
        {
            AddRemoveNodeInstruction(entity);
        }
    }

    void LinkedEntityListView::Commit()
    {
        _hasBeenCommitted = true;
        auto nodeView = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();

        for (auto [entity, diffInstruction] : _changes)
        {
            nodeView.PushComponentUpdateInstruction(entity, diffInstruction);
        }
    }

    LinkedEntityListView::ConstIterator::ConstIterator(EntityHandle currentEntityNode, Catalogue& catalogue) noexcept
        : _currentEntityNode(currentEntityNode),
          _currentComponentNode(
              currentEntityNode.Id != std::numeric_limits<EntityId>::max()
                  ? catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>().GetComponentUnsafe(
                        currentEntityNode)
                  : catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>()
                        .GetDeleteInstructionState()),
          _catalogue(&catalogue)
    {
    }

    LinkedEntityListView::ConstIterator::value_type LinkedEntityListView::ConstIterator::operator*() const noexcept
    {
        return _currentEntityNode;
    }

    LinkedEntityListView::ConstIterator& LinkedEntityListView::ConstIterator::operator++() noexcept
    {
        constexpr auto invalid = std::numeric_limits<EntityId>::max();

        // we want this because of the bidirectional policy support that we sort-of-used-to-support-but-didnt-officially
        // so I figured we should do it properly. - Matt J.
        assert_message(_currentEntityNode.Id != invalid, "Cannot increment a non-incrementable iterator");

        auto nextLocal = _currentComponentNode.next;

        if (nextLocal == invalid)
        {
            _currentComponentNode.previous = _currentEntityNode.Id;
            _currentComponentNode.next = invalid;
            _currentEntityNode = {.Id = invalid, .Generation = 0ULL};
        }
        else
        {
            _currentEntityNode.Id = nextLocal;

            _currentComponentNode =
                _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>().GetComponentUnsafe(
                    _currentEntityNode);
        }

        return *this;
    }

    LinkedEntityListView::ConstIterator& LinkedEntityListView::ConstIterator::operator--() noexcept
    {
        constexpr auto invalid = std::numeric_limits<EntityId>::max();
        auto previousLocal = _catalogue->GetEntityHandleForAllocated(_currentComponentNode.previous);

        assert_message(previousLocal.Id != invalid, "Cannot decrement a non-decrementable iterator");

        _currentEntityNode = previousLocal;

        _currentComponentNode =
            _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>().GetComponentUnsafe(
                _currentEntityNode);

        return *this;
    }

    LinkedEntityListView::ConstIterator LinkedEntityListView::ConstIterator::operator--(int) noexcept
    {
        auto original = *this;
        this->operator--();
        return original;
    }

    LinkedEntityListView::ConstIterator LinkedEntityListView::ConstIterator::operator++(int) noexcept
    {
        auto original = *this;
        this->operator++();
        return original;
    }

    [[nodiscard]] EntityHandle LinkedEntityListView::ConstIterator::GetCurrentEntityNode() const noexcept
    {
        return _currentEntityNode;
    }

    [[nodiscard]] Components::LinkedEntityListNodeComponent LinkedEntityListView::ConstIterator::GetListNode()
        const noexcept
    {
        return _currentComponentNode;
    }

    [[nodiscard]] bool LinkedEntityListView::ConstIterator::operator==(const ConstIterator& other) const noexcept
    {
        return _currentEntityNode == other._currentEntityNode;
    }

    [[nodiscard]] bool LinkedEntityListView::ConstIterator::operator!=(const ConstIterator& other) const noexcept
    {
        return !(*this == other);
    }
}
