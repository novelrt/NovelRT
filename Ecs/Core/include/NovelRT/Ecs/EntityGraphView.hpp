#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Components/EntityGraphComponent.hpp>
#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/LinkedEntityListView.hpp>
#include <NovelRT/Utilities/Lazy.hpp>

#include <limits>
#include <map>

namespace NovelRT::Ecs
{
    class Catalogue;

    class EntityGraphView
    {
    private:
        Catalogue& _catalogue;
        EntityHandle _owningEntity;
        Components::EntityGraphComponent _component;
        std::optional<LinkedEntityListView> _childrenChanges;
        std::map<EntityHandle, EntityGraphView> _externalChanges;
        bool _hasBeenCommitted;

        LinkedEntityListView& GetChildrenChanges();

    public:
        EntityGraphView(Catalogue& catalogue,
                        EntityHandle owningEntity,
                        Components::EntityGraphComponent component) noexcept;

        EntityGraphView(EntityGraphView&& other) noexcept = default;
        EntityGraphView& operator=(EntityGraphView&& other) noexcept = delete;

        ~EntityGraphView();

        [[nodiscard]] EntityHandle GetRawEntityHandle() const noexcept;

        [[nodiscard]] bool HasParent() const noexcept;

        [[nodiscard]] bool HasChildren() const noexcept;

        [[nodiscard]] Components::EntityGraphComponent& GetRawComponentData() noexcept;

        [[nodiscard]] const Components::EntityGraphComponent& GetRawComponentData() const noexcept;

        [[nodiscard]] std::vector<std::reference_wrapper<EntityGraphView>> GetOriginalChildren();

        EntityGraphView& AddInsertChildInstruction(EntityHandle newChildEntity);
        EntityGraphView& AddRemoveChildInstruction(EntityHandle childToRemove);
        void Commit();
    };
}
