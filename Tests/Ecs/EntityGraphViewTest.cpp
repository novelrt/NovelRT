// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentCache.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/Components/EntityGraphComponent.hpp>
#include <NovelRT/Ecs/Components/LinkedEntityListNodeComponent.hpp>
#include <NovelRT/Ecs/EntityCache.hpp>
#include <NovelRT/Ecs/EntityGraphView.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Ecs/SystemScheduler.hpp>
#include <gtest/gtest.h>

using namespace NovelRT::Ecs;
using namespace NovelRT::Ecs::Components;

class EntityGraphViewTest : public testing::Test
{
public:
    SystemScheduler systemScheduler;
    ComponentCache& componentCache = systemScheduler.GetComponentCache();
    EntityCache& entityCache = systemScheduler.GetEntityCache();
    Catalogue* catalogue = nullptr;
    EntityHandle parentId{};
    EntityHandle childId{};
    EntityHandle max = std::numeric_limits<EntityHandle>::max();

protected:
    void SetUp() override
    {
        componentCache = ComponentCache(1);
        componentCache.RegisterComponentType<EntityGraphComponent>("THROW_AWAY");
        componentCache.RegisterComponentType<LinkedEntityListNodeComponent>("THROW_AWAY_AGAIN");
        parentId = systemScheduler.GetEntityAllocator().Allocate();
        childId = systemScheduler.GetEntityAllocator().Allocate();
        entityCache = EntityCache(1);
        componentCache.GetComponentBuffer<EntityGraphComponent>()->PushComponentUpdateInstruction(
            0, parentId, EntityGraphComponent{.isValid = true, .parent = max, .childrenStartNode = childId});
        componentCache.GetComponentBuffer<EntityGraphComponent>()->PushComponentUpdateInstruction(
            0, childId, EntityGraphComponent{.isValid = true, .parent = parentId, .childrenStartNode = max});
        componentCache.GetComponentBuffer<LinkedEntityListNodeComponent>()->PushComponentUpdateInstruction(
            0, childId, LinkedEntityListNodeComponent());

        componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});
        catalogue = new Catalogue(0, systemScheduler);
    }

    void TearDown() override
    {
        delete catalogue;
        catalogue = nullptr;
    }
};

TEST_F(EntityGraphViewTest, CanCreateEntityGraphView)
{
    ASSERT_NO_THROW(EntityGraphView(*catalogue, parentId,
                                    catalogue->GetComponentView<EntityGraphComponent>().GetComponentUnsafe(parentId)));
}

TEST_F(EntityGraphViewTest, CanAddNewEntityAsChild)
{
    auto newChild = catalogue->CreateEntity();

    {
        EntityGraphView view(*catalogue, parentId,
                             catalogue->GetComponentView<EntityGraphComponent>().GetComponentUnsafe(parentId));
        ASSERT_NO_THROW(view.AddInsertChildInstruction(newChild));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);

    EntityGraphView view(*catalogue, parentId,
                         catalogue->GetComponentView<EntityGraphComponent>().GetComponentUnsafe(parentId));

    auto children = view.GetOriginalChildren();

    ASSERT_EQ(children.size(), 2);
    EXPECT_EQ(children[0].get().GetRawEntityHandle(), childId);
    EXPECT_EQ(children[1].get().GetRawEntityHandle(), newChild);
}

TEST_F(EntityGraphViewTest, CanRemoveExistingChild)
{
    {
        EntityGraphView view(*catalogue, parentId,
                             catalogue->GetComponentView<EntityGraphComponent>().GetComponentUnsafe(parentId));
        ASSERT_NO_THROW(view.AddRemoveChildInstruction(childId));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);

    EntityGraphView view(*catalogue, parentId,
                         catalogue->GetComponentView<EntityGraphComponent>().GetComponentUnsafe(parentId));

    EXPECT_FALSE(view.HasChildren());
    EXPECT_EQ(view.GetOriginalChildren().size(), 0);
}

TEST_F(EntityGraphViewTest, CanAddAndRemoveChildren)
{
    auto newChild = catalogue->CreateEntity();

    {
        EntityGraphView view(*catalogue, parentId,
                             catalogue->GetComponentView<EntityGraphComponent>().GetComponentUnsafe(parentId));
        ASSERT_NO_THROW(view.AddInsertChildInstruction(newChild));
        ASSERT_NO_THROW(view.AddRemoveChildInstruction(childId));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);

    EntityGraphView view(*catalogue, parentId,
                         catalogue->GetComponentView<EntityGraphComponent>().GetComponentUnsafe(parentId));

    auto children = view.GetOriginalChildren();

    ASSERT_EQ(children.size(), 1);
    EXPECT_EQ(children[0].get().GetRawEntityHandle(), newChild);
}

TEST_F(EntityGraphViewTest, CanRemoveAndAddChildren)
{
    auto newChild = catalogue->CreateEntity();

    {
        EntityGraphView view(*catalogue, parentId,
                             catalogue->GetComponentView<EntityGraphComponent>().GetComponentUnsafe(parentId));
        ASSERT_NO_THROW(view.AddRemoveChildInstruction(childId));
        ASSERT_NO_THROW(view.AddInsertChildInstruction(newChild));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);

    EntityGraphView view(*catalogue, parentId,
                         catalogue->GetComponentView<EntityGraphComponent>().GetComponentUnsafe(parentId));

    auto children = view.GetOriginalChildren();

    ASSERT_EQ(children.size(), 1);
    EXPECT_EQ(children[0].get().GetRawEntityHandle(), newChild);
}

TEST_F(EntityGraphViewTest, AddingChildrenToEmptyParentDoesNotCreatePlaceholderChild)
{
    const auto emptyParent = catalogue->CreateEntity();
    const auto first = catalogue->CreateEntity();
    const auto second = catalogue->CreateEntity();

    {
        EntityGraphView view(*catalogue, emptyParent, EntityGraphComponent{});
        EXPECT_FALSE(view.HasChildren());
        EXPECT_TRUE(view.GetOriginalChildren().empty());
        view.AddInsertChildInstruction(first);
        view.AddInsertChildInstruction(second);
    }

    componentCache.PrepAllBuffersForNextFrame({});
    EntityGraphView view(*catalogue, emptyParent,
                         catalogue->GetComponentView<EntityGraphComponent>().GetComponent(emptyParent));
    auto children = view.GetOriginalChildren();
    ASSERT_EQ(children.size(), 2);
    EXPECT_EQ(children[0].get().GetRawEntityHandle(), first);
    EXPECT_EQ(children[1].get().GetRawEntityHandle(), second);
    EXPECT_EQ(componentCache.GetComponentBuffer<LinkedEntityListNodeComponent>()->GetImmutableDataLength(), 3);
}

TEST_F(EntityGraphViewTest, CanRemoveAndReaddOnlyChildInSameFrame)
{
    {
        EntityGraphView view(*catalogue, parentId,
                             catalogue->GetComponentView<EntityGraphComponent>().GetComponent(parentId));
        view.AddRemoveChildInstruction(childId);
        EXPECT_FALSE(view.HasChildren());
        view.AddInsertChildInstruction(childId);
        EXPECT_TRUE(view.HasChildren());
    }

    componentCache.PrepAllBuffersForNextFrame({});
    EntityGraphView view(*catalogue, parentId,
                         catalogue->GetComponentView<EntityGraphComponent>().GetComponent(parentId));
    auto children = view.GetOriginalChildren();
    ASSERT_EQ(children.size(), 1);
    EXPECT_EQ(children[0].get().GetRawEntityHandle(), childId);
    EXPECT_EQ(children[0].get().GetRawComponentData().parent, parentId);
}

TEST_F(EntityGraphViewTest, CanRemoveAllChildrenInSameFrame)
{
    const auto second = catalogue->CreateEntity();
    {
        EntityGraphView view(*catalogue, parentId,
                             catalogue->GetComponentView<EntityGraphComponent>().GetComponent(parentId));
        view.AddInsertChildInstruction(second);
        view.AddRemoveChildInstruction(childId);
        view.AddRemoveChildInstruction(second);
        EXPECT_FALSE(view.HasChildren());
    }

    componentCache.PrepAllBuffersForNextFrame({});
    EntityGraphView view(*catalogue, parentId,
                         catalogue->GetComponentView<EntityGraphComponent>().GetComponent(parentId));
    EXPECT_FALSE(view.HasChildren());
    EXPECT_TRUE(view.GetOriginalChildren().empty());
    EXPECT_EQ(componentCache.GetComponentBuffer<LinkedEntityListNodeComponent>()->GetImmutableDataLength(), 0);
}
