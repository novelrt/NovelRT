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
    EntityId& LinkedEntityListView::UpdateExistingChangesForAddBeforeOperation(
        EntityId& newNode,
        LinkedEntityListView::ConstIterator& nextIt,
        const ComponentView<Components::LinkedEntityListNodeComponent>& nodeView,
        EntityId& existingNextNode)
    {
        auto nextDiffInstruction = _changes[existingNextNode];

        while (nextIt != begin() && nextDiffInstruction == nodeView.GetDeleteInstructionState())
        {
            nextIt--;
            existingNextNode = nextIt.GetCurrentEntityNode();

            if (_changes.ContainsKey(existingNextNode))
            {
                nextDiffInstruction = _changes[existingNextNode];
                continue;
            }

            break;
        }

        Components::LinkedEntityListNodeComponent finalDiffInstructionForNext{};

        if (_changes.ContainsKey(existingNextNode))
        {
            finalDiffInstructionForNext = _changes[existingNextNode];
        }
        else if (!nodeView.TryGetComponent(existingNextNode, finalDiffInstructionForNext))
        {
            finalDiffInstructionForNext = nodeView.GetDeleteInstructionState();
        }

        auto previousIt = begin();
        EntityId existingPreviousNode = previousIt.GetCurrentEntityNode();

        while (existingPreviousNode != finalDiffInstructionForNext.previous && previousIt != end())
        {
            previousIt++;
            existingPreviousNode = previousIt.GetCurrentEntityNode();
        }

        if (_changes.ContainsKey(existingPreviousNode))
        {
            auto previousDiffInstruction = _changes[existingPreviousNode];

            while (previousIt != end() && previousDiffInstruction == nodeView.GetDeleteInstructionState())
            {
                previousIt++;
                existingPreviousNode = previousIt.GetCurrentEntityNode();

                if (_changes.ContainsKey(existingPreviousNode))
                {
                    previousDiffInstruction = _changes[existingPreviousNode];
                    continue;
                }

                break;
            }
        }

        Components::LinkedEntityListNodeComponent finalDiffInstructionForPrevious{};

        if (_changes.ContainsKey(existingPreviousNode))
        {
            finalDiffInstructionForPrevious = _changes[existingPreviousNode];
        }
        else if (!nodeView.TryGetComponent(existingPreviousNode, finalDiffInstructionForPrevious))
        {
            finalDiffInstructionForPrevious = nodeView.GetDeleteInstructionState();
        }

        bool hasPrevious = finalDiffInstructionForPrevious != nodeView.GetDeleteInstructionState();
        bool hasNext = finalDiffInstructionForNext != nodeView.GetDeleteInstructionState();

        if (hasPrevious)
        {
            finalDiffInstructionForNext.next = newNode;

            if (_changes.ContainsKey(existingNextNode))
            {
                _changes.Insert(existingNextNode, finalDiffInstructionForNext);
            }
            else
            {
                _changes[existingNextNode] = finalDiffInstructionForNext;
            }
        }

        if (hasNext)
        {
            finalDiffInstructionForNext.previous = newNode;

            if (_changes.ContainsKey(existingNextNode))
            {
                _changes.Insert(existingNextNode, finalDiffInstructionForNext);

                if ((_newBeginPostDiff.has_value() && existingNextNode == _newBeginPostDiff.value()) ||
                    _begin == existingNextNode)
                {
                    _newTailPostDiff = newNode;
                }
            }
            else
            {
                _changes[existingNextNode] = finalDiffInstructionForNext;

                if (_begin == existingNextNode)
                {
                    _newTailPostDiff = newNode;
                }
            }
        }

        _changes.Insert(newNode,
                        Components::LinkedEntityListNodeComponent{
                            .IsValid = true,
                            .previous = hasPrevious ? existingNextNode : EntityId(std::numeric_limits<EntityId>::max()),
                            .next = hasNext ? existingNextNode : EntityId(std::numeric_limits<EntityId>::max())});
        return existingNextNode;
    }

    EntityId& LinkedEntityListView::UpdateExistingChangesForAddAfterOperation(
        EntityId& newNode,
        LinkedEntityListView::ConstIterator& previousIt,
        const ComponentView<Components::LinkedEntityListNodeComponent>& nodeView,
        EntityId& existingPreviousNode)
    {
        auto previousDiffInstruction = _changes[existingPreviousNode];

        while (previousIt != begin() && previousDiffInstruction == nodeView.GetDeleteInstructionState())
        {
            --previousIt;
            existingPreviousNode = previousIt.GetCurrentEntityNode();

            if (_changes.ContainsKey(existingPreviousNode))
            {
                previousDiffInstruction = _changes[existingPreviousNode];
                continue;
            }

            break;
        }

        Components::LinkedEntityListNodeComponent finalDiffInstructionForPrevious{};

        if (_changes.ContainsKey(existingPreviousNode))
        {
            finalDiffInstructionForPrevious = _changes[existingPreviousNode];
        }
        else if (!nodeView.TryGetComponent(existingPreviousNode, finalDiffInstructionForPrevious))
        {
            finalDiffInstructionForPrevious = nodeView.GetDeleteInstructionState();
        }

        auto nextIt = begin();
        EntityId existingNextNode = nextIt.GetCurrentEntityNode();

        while (nextIt != end() && existingNextNode != finalDiffInstructionForPrevious.next)
        {
            ++nextIt;
            existingNextNode = nextIt.GetCurrentEntityNode();
        }

        if (_changes.ContainsKey(existingNextNode))
        {
            auto nextDiffInstruction = _changes[existingNextNode];

            while (nextIt != end() && nextDiffInstruction == nodeView.GetDeleteInstructionState())
            {
                ++nextIt;
                existingNextNode = nextIt.GetCurrentEntityNode();

                if (_changes.ContainsKey(existingNextNode))
                {
                    nextDiffInstruction = _changes[existingNextNode];
                    continue;
                }

                break;
            }
        }

        Components::LinkedEntityListNodeComponent finalDiffInstructionForNext{};

        if (_changes.ContainsKey(existingNextNode))
        {
            finalDiffInstructionForNext = _changes[existingNextNode];
        }
        else if (!nodeView.TryGetComponent(existingNextNode, finalDiffInstructionForNext))
        {
            finalDiffInstructionForNext = nodeView.GetDeleteInstructionState();
        }

        bool hasPrevious = finalDiffInstructionForPrevious != nodeView.GetDeleteInstructionState();
        bool hasNext = finalDiffInstructionForNext != nodeView.GetDeleteInstructionState();

        if (hasPrevious)
        {
            finalDiffInstructionForPrevious.next = newNode;

            if (_changes.ContainsKey(existingPreviousNode))
            {
                _changes.Insert(existingPreviousNode, finalDiffInstructionForPrevious);

                if ((_newTailPostDiff.has_value() && existingPreviousNode == _newTailPostDiff.value()) ||
                    _tail == existingPreviousNode)
                {
                    _newTailPostDiff = newNode;
                }
            }
            else
            {
                _changes[existingPreviousNode] = finalDiffInstructionForPrevious;

                if (_tail == existingPreviousNode)
                {
                    _newTailPostDiff = newNode;
                }
            }
        }

        if (hasNext)
        {
            finalDiffInstructionForNext.previous = newNode;

            if (_changes.ContainsKey(existingNextNode))
            {
                _changes.Insert(existingNextNode, finalDiffInstructionForNext);
            }
            else
            {
                _changes[existingNextNode] = finalDiffInstructionForNext;
            }
        }

        _changes.Insert(
            newNode,
            Components::LinkedEntityListNodeComponent{
                .IsValid = true,
                .previous = hasPrevious ? existingPreviousNode : EntityId(std::numeric_limits<EntityId>::max()),
                .next = hasNext ? existingNextNode : EntityId(std::numeric_limits<EntityId>::max())});

        return existingPreviousNode;
    }

    LinkedEntityListView::LinkedEntityListView(EntityId node, Catalogue& catalogue) noexcept
        : _begin(node), _tail(_end), _hasBeenCommitted(false), _changes{}, _catalogue(&catalogue)
    {
        if (_begin == std::numeric_limits<EntityId>::max())
        {
            return;
        }

        auto view = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();
        Components::LinkedEntityListNodeComponent currentBeginComponent{};

        if (!view.TryGetComponent(_begin, currentBeginComponent))
        {
            _changes.Insert(_begin, Components::LinkedEntityListNodeComponent{});
        }
        else
        {
            while (currentBeginComponent.previous != std::numeric_limits<EntityId>::max())
            {
                _begin = currentBeginComponent.previous;
                currentBeginComponent = view.GetComponentUnsafe(_begin);
            }

            currentBeginComponent = view.GetComponentUnsafe(_begin);
            if (currentBeginComponent.next != std::numeric_limits<EntityId>::max())
            {
                _tail = currentBeginComponent.next;
                auto currentEndComponent = view.GetComponentUnsafe(currentBeginComponent.next);

                while (currentEndComponent.next != std::numeric_limits<EntityId>::max())
                {
                    _tail = currentEndComponent.next;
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

    [[nodiscard]] EntityId LinkedEntityListView::operator[](size_t index) const noexcept
    {
        auto it = begin();
        for (size_t i = 0; i < index; i++)
        {
            it++;
        }

        return it.GetCurrentEntityNode();
    }

    [[nodiscard]] bool LinkedEntityListView::ContainsNode(EntityId target) const noexcept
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

    void LinkedEntityListView::AddInsertBeforeIndexInstruction(size_t index, EntityId newNode)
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
        EntityId existingPreviousNode = nextIt.GetCurrentEntityNode();

        if (_changes.ContainsKey(existingPreviousNode) || _changes.ContainsKey(nextIt.GetListNode().previous))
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
                .IsValid = true, .previous = previousEntityId, .next = nextEntityId};

            _changes.Insert(newNode, newInstruction);

            if (previousEntityId != max)
            {
                auto previousNodeComponent = nodeView.GetComponentUnsafe(previousEntityId);
                previousNodeComponent.next = newNode;
                _changes.Insert(previousEntityId, previousNodeComponent);
            }

            if (nextEntityId != max)
            {
                nextNodeComponent.previous = newNode;
                _changes.Insert(nextEntityId, nextNodeComponent);
            }
        }

        if (_newTailPostDiff.has_value() && _newTailPostDiff.value() == existingPreviousNode)
        {
            _newTailPostDiff = newNode;
        }
    }

    void LinkedEntityListView::AddInsertAfterIndexInstruction(size_t index, EntityId newNode)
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
        EntityId existingPreviousNode = previousIt.GetCurrentEntityNode();

        if (_changes.ContainsKey(existingPreviousNode) || _changes.ContainsKey(previousIt.GetListNode().next))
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
                .IsValid = true, .previous = previousEntityId, .next = nextEntityId};
            _changes.Insert(newNode, newInstruction);

            previousNodeComponent.next = newNode;
            nextNodeComponent.previous = newNode;

            if (previousEntityId != max)
            {
                _changes.Insert(previousEntityId, previousNodeComponent);
            }

            if (nextEntityId != max)
            {
                _changes.Insert(nextEntityId, nextNodeComponent);
            }
        }

        if (_newTailPostDiff.has_value() && _newTailPostDiff.value() == existingPreviousNode)
        {
            _newTailPostDiff = newNode;
        }
    }
    [[nodiscard]] bool LinkedEntityListView::TryGetComposedDiffInstruction(
        EntityId node,
        Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept
    {
        if (_changes.ContainsKey(node))
        {
            outNodeComponent = _changes[node];
            return true;
        }

        return false;
    }
    [[nodiscard]] bool LinkedEntityListView::TryGetComposedDiffInstructionAtBeginning(
        Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept
    {
        if (_newBeginPostDiff.has_value())
        {
            outNodeComponent = _changes[_newBeginPostDiff.value()];
            return true;
        }

        return false;
    }
    [[nodiscard]] bool LinkedEntityListView::TryGetComposedDiffInstructionAtEnd(
        Components::LinkedEntityListNodeComponent& outNodeComponent) const noexcept
    {
        if (_newTailPostDiff.has_value() && _newTailPostDiff.value() != std::numeric_limits<EntityId>::max())
        {
            outNodeComponent = _changes[_newTailPostDiff.value()];
            return true;
        }

        return false;
    }
    [[nodiscard]] bool LinkedEntityListView::TryGetNewNodeAtBeginning(EntityId& outEntityId) const noexcept
    {
        if (_newBeginPostDiff.has_value())
        {
            outEntityId = _newBeginPostDiff.value();
            return true;
        }

        return false;
    }
    [[nodiscard]] bool LinkedEntityListView::TryGetNewNodeAtEnd(EntityId& outEntityId) const noexcept
    {
        if (_newTailPostDiff.has_value())
        {
            outEntityId = _newTailPostDiff.value();
            return true;
        }

        return false;
    }
    [[nodiscard]] EntityId LinkedEntityListView::GetOriginalBeginning() const noexcept
    {
        return _begin;
    }
    [[nodiscard]] EntityId LinkedEntityListView::GetOriginalEnd() const noexcept
    {
        if (_tail == std::numeric_limits<EntityId>::max())
        {
            return _begin;
        }
        else
        {
            return _tail;
        }
    }

    void LinkedEntityListView::AddInsertAtBackInstruction(EntityId newNode)
    {
        auto nodeView = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();

        if (_newTailPostDiff.has_value() && _newTailPostDiff.value() != std::numeric_limits<EntityId>::max())
        {
            auto& tailDiffComponent = _changes[_newTailPostDiff.value()];
            tailDiffComponent.next = newNode;
            Components::LinkedEntityListNodeComponent newTailComponent{};
            newTailComponent.previous = _newTailPostDiff.value();
            _newTailPostDiff = newNode;
            _changes.Insert(newNode, newTailComponent);
        }
        else
        {
            EntityId finalPrevious = 0;

            if (_newTailPostDiff.has_value() && _newTailPostDiff.value() == std::numeric_limits<EntityId>::max())
            {
                finalPrevious = std::numeric_limits<EntityId>::max();
                _newBeginPostDiff = newNode;
            }
            else if (_tail != std::numeric_limits<EntityId>::max())
            {
                auto last = nodeView.GetComponentUnsafe(_tail);
                last.next = newNode;
                _changes.Insert(_tail, last);
                finalPrevious = _tail;
            }
            else if (_newBeginPostDiff.has_value() && _newBeginPostDiff.value() != std::numeric_limits<EntityId>::max())
            {
                auto& newBeginComponent = _changes[_newBeginPostDiff.value()];
                newBeginComponent.next = newNode;
                finalPrevious = _newBeginPostDiff.value();
            }
            else if (_changes.ContainsKey(_begin))
            {
                auto& beginComponent = _changes[_begin];

                if (beginComponent != nodeView.GetDeleteInstructionState())
                {
                    beginComponent.next = newNode;
                    finalPrevious = _begin;
                }
                else
                {
                    finalPrevious = std::numeric_limits<EntityId>::max();
                }
            }
            else
            {
                auto beginComponentDiff = nodeView.GetComponentUnsafe(_begin);
                beginComponentDiff.next = newNode;
                _changes.Insert(_begin, beginComponentDiff);
                finalPrevious = _begin;
            }

            _newTailPostDiff = newNode;
            _changes.Insert(
                newNode, Components::LinkedEntityListNodeComponent{
                             .IsValid = true, .previous = finalPrevious, .next = std::numeric_limits<EntityId>::max()});
        }
    }

    void LinkedEntityListView::AddInsertAtFrontInstruction(EntityId newNode)
    {
        auto nodeView = _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>();

        if (_newBeginPostDiff.has_value() && _newBeginPostDiff.value() != std::numeric_limits<EntityId>::max())
        {
            auto& beginDiffComponent = _changes[_newBeginPostDiff.value()];
            beginDiffComponent.previous = newNode;
            Components::LinkedEntityListNodeComponent newBeginComponent{};
            newBeginComponent.next = _newBeginPostDiff.value();
            _newBeginPostDiff = newNode;
            _changes.Insert(newNode, newBeginComponent);
        }
        else
        {
            EntityId finalNext = 0;

            if (_changes.ContainsKey(_begin))
            {
                auto& beginComponent = _changes[_begin];

                if (beginComponent != nodeView.GetDeleteInstructionState())
                {
                    beginComponent.previous = newNode;
                    finalNext = _begin;
                }
                else
                {
                    finalNext = std::numeric_limits<EntityId>::max();
                }
            }
            else
            {
                auto beginComponentDiff = nodeView.GetComponentUnsafe(_begin);
                beginComponentDiff.previous = newNode;
                _changes.Insert(_begin, beginComponentDiff);
                finalNext = _begin;
                // throw Exceptions::InvalidOperationException("I can't do that dave.");
            }

            _newBeginPostDiff = newNode;
            if (finalNext == std::numeric_limits<EntityId>::max())
            {
                _newTailPostDiff = newNode;
            }
            _changes.Insert(newNode,
                            Components::LinkedEntityListNodeComponent{
                                .IsValid = true, .previous = std::numeric_limits<EntityId>::max(), .next = finalNext});
        }
    }

    void LinkedEntityListView::AddRemoveNodeInstruction(EntityId nodeToRemove)
    {
        using Node = Components::LinkedEntityListNodeComponent;

        constexpr auto invalid = std::numeric_limits<EntityId>::max();

        auto nodeView = _catalogue->GetComponentView<Node>();
        const auto deletionState = nodeView.GetDeleteInstructionState();

        auto getNode = [&](EntityId id) -> Node
        {
            if (_changes.ContainsKey(id))
            {
                return _changes[id];
            }

            return nodeView.GetComponentUnsafe(id);
        };

        auto setNode = [&](EntityId id, const Node& component)
        {
            if (_changes.ContainsKey(id))
            {
                _changes[id] = component;
            }
            else
            {
                _changes.Insert(id, component);
            }
        };

        if (!_changes.ContainsKey(nodeToRemove) &&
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
            auto previous = getNode(component.previous);
            previous.next = component.next;

            setNode(component.previous, previous);
        }

        if (component.next != invalid)
        {
            auto next = getNode(component.next);
            next.previous = component.previous;

            setNode(component.next, next);
        }

        if (nodeToRemove == _newBeginPostDiff.value_or(_begin))
        {
            _newBeginPostDiff = component.next;
        }

        if (nodeToRemove == _newTailPostDiff.value_or(_tail == invalid ? _begin : _tail))
        {
            _newTailPostDiff = component.previous;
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

    LinkedEntityListView::ConstIterator::ConstIterator(EntityId currentEntityNode, Catalogue& catalogue) noexcept
        : _currentEntityNode(currentEntityNode),
          _currentComponentNode(
              currentEntityNode != std::numeric_limits<EntityId>::max()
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
        assert_message(_currentEntityNode != invalid, "Cannot increment a non-incrementable iterator");

        auto nextLocal = _currentComponentNode.next;

        if (nextLocal == invalid)
        {
            _currentComponentNode.previous = _currentEntityNode;
            _currentComponentNode.next = invalid;
            _currentEntityNode = invalid;
        }
        else
        {
            _currentEntityNode = nextLocal;

            _currentComponentNode =
                _catalogue->GetComponentView<Components::LinkedEntityListNodeComponent>().GetComponentUnsafe(
                    _currentEntityNode);
        }

        return *this;
    }

    LinkedEntityListView::ConstIterator& LinkedEntityListView::ConstIterator::operator--() noexcept
    {
        constexpr auto invalid = std::numeric_limits<EntityId>::max();
        auto previousLocal = _currentComponentNode.previous;

        assert_message(previousLocal != invalid, "Cannot decrement a non-decrementable iterator");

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

    [[nodiscard]] EntityId LinkedEntityListView::ConstIterator::GetCurrentEntityNode() const noexcept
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
