// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/Components/EntityGraphComponent.hpp>
#include <NovelRT/Ecs/EntityGraphView.hpp>
#include <NovelRT/Ecs/LinkedEntityListView.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Exceptions/InvalidOperationException.hpp>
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

        if (_component.childrenStartNode == std::numeric_limits<EntityHandle>::max())
        {
            // TODO: Hacky hack hack, this entire type needs redoing but I am trying to get this out the door.
            // Will fix in Reimu.1.1 or newer. - Matt J.
            throw Exceptions::InvalidOperationException("An entity with no children has no linked child list.");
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

    [[nodiscard]] EntityHandle EntityGraphView::GetRawEntityHandle() const noexcept
    {
        return _owningEntity;
    }

    [[nodiscard]] bool EntityGraphView::HasParent() const noexcept
    {
        return _component.parent != std::numeric_limits<EntityHandle>::max();
    }

    [[nodiscard]] bool EntityGraphView::HasChildren() const noexcept
    {
        return _component.childrenStartNode != std::numeric_limits<EntityHandle>::max();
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

        if (_component.childrenStartNode == std::numeric_limits<EntityHandle>::max())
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
            _externalChanges.try_emplace(newChildEntity, _catalogue, newChildEntity, component);
        }

        if (component.parent != std::numeric_limits<EntityHandle>::max() &&
            !_externalChanges.contains(component.parent))
        {
            _externalChanges.try_emplace(component.parent, _catalogue, _component.parent,
                                         view.GetComponent(component.parent));
            auto& returnView = _externalChanges.at(component.parent);
            returnView.AddRemoveChildInstruction(newChildEntity);
            component.parent = _owningEntity;
        }

        auto& graphView = _externalChanges.at(newChildEntity);
        graphView.GetRawComponentData().parent = _owningEntity;
        if (_component.childrenStartNode == std::numeric_limits<EntityHandle>::max())
        {
            _component.childrenStartNode = newChildEntity;
            _catalogue.GetComponentView<Components::LinkedEntityListNodeComponent>().PushComponentAssignmentInstruction(
                newChildEntity, Components::LinkedEntityListNodeComponent{});
        }
        else
        {
            GetChildrenChanges().AddInsertAtBackInstruction(newChildEntity);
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
            _externalChanges.try_emplace(childToRemove, _catalogue, childToRemove, component);
        }

        auto& childGraphView = _externalChanges.at(childToRemove);
        component = childGraphView.GetRawComponentData();

        if (component.parent != _owningEntity)
        {
            throw Exceptions::NotSupportedException(
                "The provided entity is not a child of the entity that this entityGraphView manages.");
        }

        // TODO: omega hacky to get this working. Again I really need to rework the type but I am REALLY
        // out of time. Reimu.1.1 or later will solve this. - Matt J.
        auto& children = GetChildrenChanges();
        if (children.HasSingleNode() && _component.childrenStartNode == childToRemove)
        {
            children.Commit();
            _childrenChanges.reset();
            linkedListView.RemoveComponent(childToRemove);
            _component.childrenStartNode = std::numeric_limits<EntityHandle>::max();
        }
        else
        {
            children.AddRemoveNodeInstruction(childToRemove);
            if (_component.childrenStartNode == childToRemove &&
                !children.TryGetNewNodeAtBeginning(_component.childrenStartNode))
            {
                _component.childrenStartNode = std::numeric_limits<EntityHandle>::max();
            }
        }

        childGraphView.GetRawComponentData().parent = std::numeric_limits<EntityHandle>::max();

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
