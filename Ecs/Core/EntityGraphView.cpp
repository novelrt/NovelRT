// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/Components/EntityGraphComponent.hpp>
#include <NovelRT/Ecs/EntityGraphView.hpp>
#include <NovelRT/Ecs/LinkedEntityListView.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Exceptions/NotSupportedException.hpp>
#include <NovelRT/Utilities/Macros.hpp>

namespace NovelRT::Ecs
{
    LinkedEntityListView& EntityGraphView::GetChildrenChanges()
    {
        if (_childrenChanges.has_value())
        {
            return _childrenChanges.value();
        }

        if (_component.childrenStartNode == std::numeric_limits<EntityId>::max())
        {
            _component.childrenStartNode = _catalogue.CreateEntity().Id;
            Components::EntityGraphComponent newComponent{};
            newComponent.parent = _owningEntity.Id;
            _externalChanges.emplace(
                _component.childrenStartNode,
                EntityGraphView(_catalogue, _catalogue.GetEntityHandleForAllocated(_component.childrenStartNode),
                                newComponent));
        }

        return _childrenChanges.emplace(_component.childrenStartNode, _catalogue);
    }

    EntityGraphView::EntityGraphView(Catalogue& catalogue,
                                     EntityHandle owningEntity,
                                     Components::EntityGraphComponent component) noexcept
        : _catalogue(catalogue),
          _owningEntity(owningEntity),
          _component(component),
          _childrenChanges(std::nullopt),
          _hasBeenCommitted(false)
    {
    }

    EntityGraphView::~EntityGraphView()
    {
        if (!_hasBeenCommitted)
        {
            Commit();
        }
    }

    [[nodiscard]] EntityHandle EntityGraphView::GetRawEntityId() const noexcept
    {
        return _owningEntity;
    }

    [[nodiscard]] bool EntityGraphView::HasParent() const noexcept
    {
        return _component.parent != std::numeric_limits<EntityId>::max();
    }

    [[nodiscard]] bool EntityGraphView::HasChildren() const noexcept
    {
        return _component.childrenStartNode != std::numeric_limits<EntityId>::max();
    }

    [[nodiscard]] Components::EntityGraphComponent& EntityGraphView::GetRawComponentData() noexcept
    {
        return _component;
    }

    [[nodiscard]] const Components::EntityGraphComponent& EntityGraphView::GetRawComponentData() const noexcept
    {
        return _component;
    }

    std::vector<std::reference_wrapper<EntityGraphView>> EntityGraphView::GetOriginalChildren()
    {

        auto view = _catalogue.GetComponentView<Components::EntityGraphComponent>();

        std::vector<std::reference_wrapper<EntityGraphView>> returnVec{};

        if (_component.childrenStartNode == std::numeric_limits<EntityId>::max())
        {
            return returnVec;
        }

        for (EntityHandle child : GetChildrenChanges())
        {
            if (!_externalChanges.contains(child))
            {
                _externalChanges.emplace(child, EntityGraphView(_catalogue, child, view.GetComponentUnsafe(child)));
            }

            returnVec.emplace_back(_externalChanges.at(child));
        }

        return returnVec;
    }

    EntityGraphView& EntityGraphView::AddInsertChildInstruction(EntityHandle newChildEntity)
    {
        auto view = _catalogue.GetComponentView<Components::EntityGraphComponent>();
        Components::EntityGraphComponent component{};

        if (!_externalChanges.contains(newChildEntity))
        {
            unused(view.TryGetComponent(newChildEntity, component));
            _externalChanges.emplace(newChildEntity, EntityGraphView(_catalogue, newChildEntity, component));
        }

        if (component.parent != std::numeric_limits<EntityId>::max() &&
            !_externalChanges.contains(_catalogue.GetEntityHandleForAllocated(component.parent)))
        {
            _externalChanges.emplace(
                component.parent, EntityGraphView(_catalogue, _catalogue.GetEntityHandleForAllocated(_component.parent),
                                                  view.GetComponent(component.parent)));
            auto& returnView = _externalChanges.at(_catalogue.GetEntityHandleForAllocated(component.parent));
            returnView.AddRemoveChildInstruction(newChildEntity);
            component.parent = _owningEntity.Id;
        }

        auto& graphView = _externalChanges.at(newChildEntity);
        graphView.GetRawComponentData().parent = _owningEntity.Id;
        GetChildrenChanges().AddInsertAtBackInstruction(newChildEntity);

        if (_component.childrenStartNode == std::numeric_limits<EntityId>::max())
        {
            _component.childrenStartNode = newChildEntity.Id;
        }

        return graphView;
    }

    EntityGraphView& EntityGraphView::AddRemoveChildInstruction(EntityHandle childToRemove)
    {
        auto [entityGraphView, linkedListView] =
            _catalogue.GetComponentViews<Components::EntityGraphComponent, Components::LinkedEntityListNodeComponent>();
        Components::EntityGraphComponent component{};

        if (!_externalChanges.contains(childToRemove))
        {
            component = entityGraphView.GetComponent(childToRemove);
            _externalChanges.emplace(childToRemove, EntityGraphView(_catalogue, childToRemove, component));
        }

        auto& childGraphView = _externalChanges.at(childToRemove);
        component = childGraphView.GetRawComponentData();

        if (_catalogue.GetEntityHandleForAllocated(component.parent) != _owningEntity)
        {
            throw Exceptions::NotSupportedException(
                "The provided entity is not a child of the entity that this entityGraphView manages.");
        }

        childGraphView.GetRawComponentData().parent = std::numeric_limits<EntityId>::max();
        GetChildrenChanges().AddRemoveNodeInstruction(childToRemove);

        if (_component.childrenStartNode == childToRemove.Id &&
            !GetChildrenChanges().TryGetNewNodeAtBeginning(_component.childrenStartNode))
        {
            _component.childrenStartNode = std::numeric_limits<EntityId>::max();
        }

        return childGraphView;
    }

    void EntityGraphView::Commit()
    {
        if (_hasBeenCommitted)
        {
            return;
        }

        _hasBeenCommitted = true;
        for (auto&& [entity, view] : _externalChanges)
        {
            view.Commit();
        }

        auto view = _catalogue.GetComponentView<Components::EntityGraphComponent>();

        if (_childrenChanges.has_value())
        {
            _childrenChanges.value().Commit();
        }

        view.PushComponentUpdateInstruction(_owningEntity, _component);
    }
}
