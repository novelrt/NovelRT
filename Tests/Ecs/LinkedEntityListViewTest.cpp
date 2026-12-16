// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentBufferMemoryContainer.hpp>
#include <NovelRT/Ecs/ComponentCache.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/Components/EntityGraphComponent.hpp>
#include <NovelRT/Ecs/Components/LinkedEntityListNodeComponent.hpp>
#include <NovelRT/Ecs/EntityCache.hpp>
#include <NovelRT/Ecs/EntityGraphView.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Ecs/SparseSetMemoryContainer.hpp>
#include <NovelRT/Ecs/SystemScheduler.hpp>
#include <algorithm>
#include <gtest/gtest.h>

using namespace NovelRT::Ecs;
using namespace NovelRT::Ecs::Components;

class LinkedEntityListViewTest : public testing::Test
{
public:
    SystemScheduler systemScheduler;
    ComponentCache& componentCache = systemScheduler.GetComponentCache();
    EntityCache& entityCache = systemScheduler.GetEntityCache();
    Catalogue* catalogue = nullptr;
    EntityHandle rootListId = 0;
    EntityHandle max = std::numeric_limits<EntityHandle>::max();

protected:
    void SetUp() override
    {
        componentCache = ComponentCache(1);
        componentCache.RegisterComponentType(LinkedEntityListNodeComponent{false}, "THROW_AWAY");
        rootListId = systemScheduler.GetEntityAllocator().Allocate().Id;
        componentCache.GetComponentBuffer<LinkedEntityListNodeComponent>().PushComponentUpdateInstruction(
            0, rootListId, LinkedEntityListNodeComponent());
        entityCache = EntityCache(1);

        componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});
        catalogue = new Catalogue(0, systemScheduler);
    }

    void TearDown() override
    {
        delete catalogue;
        catalogue = nullptr;
    }
};

TEST_F(LinkedEntityListViewTest, CanCreateInstance)
{
    EXPECT_NO_THROW(LinkedEntityListView(rootListId, *catalogue));
}

TEST_F(LinkedEntityListViewTest, CanAddNodeUsingAddInsertAtBackInstruction)
{
    auto nextId = catalogue->CreateEntity();

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddInsertAtBackInstruction(nextId));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(2, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(rootListId).previous, max);
    EXPECT_EQ(view.GetComponent(rootListId).next, nextId);
    EXPECT_EQ(view.GetComponent(nextId).previous, rootListId);
    EXPECT_EQ(view.GetComponent(nextId).next, max);
}

TEST_F(LinkedEntityListViewTest, CanAddNodeUsingAddInsertAtFrontInstruction)
{
    auto newPreviousId = catalogue->CreateEntity();
    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddInsertAtFrontInstruction(newPreviousId));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(2, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(rootListId).previous, newPreviousId);
    EXPECT_EQ(view.GetComponent(rootListId).next, max);
    EXPECT_EQ(view.GetComponent(newPreviousId).previous, max);
    EXPECT_EQ(view.GetComponent(newPreviousId).next, rootListId);
}

TEST_F(LinkedEntityListViewTest, CanAddNodeUsingAddInsertBeforeIndexInstruction)
{
    auto newPreviousId = catalogue->CreateEntity();
    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddInsertBeforeIndexInstruction(0, newPreviousId));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(2, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(rootListId).previous, newPreviousId);
    EXPECT_EQ(view.GetComponent(rootListId).next, max);
    EXPECT_EQ(view.GetComponent(newPreviousId).previous, max);
    EXPECT_EQ(view.GetComponent(newPreviousId).next, rootListId);
}

TEST_F(LinkedEntityListViewTest, CanAddNodeUsingAddInsertAfterIndexInstruction)
{
    auto nextId = catalogue->CreateEntity();
    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddInsertAfterIndexInstruction(0, nextId));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(2, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(rootListId).previous, max);
    EXPECT_EQ(view.GetComponent(rootListId).next, nextId);
    EXPECT_EQ(view.GetComponent(nextId).previous, rootListId);
    EXPECT_EQ(view.GetComponent(nextId).next, max);
}

TEST_F(LinkedEntityListViewTest, CanRemoveNodeUsingNodeId)
{
    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(0, view.GetImmutableDataLength());
}

TEST_F(LinkedEntityListViewTest, CanAddAndRemoveInSameCommitUsingInsertBeforeIndex)
{
    auto previousId = catalogue->CreateEntity();

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddInsertBeforeIndexInstruction(0, previousId));
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(1, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(previousId).previous, max);
    EXPECT_EQ(view.GetComponent(previousId).next, max);
}

TEST_F(LinkedEntityListViewTest, CanRemoveAndAddInSameCommitUsingInsertBeforeIndex)
{
    auto previousId = catalogue->CreateEntity();

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
        ASSERT_NO_THROW(view.AddInsertBeforeIndexInstruction(0, previousId));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(1, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(previousId).previous, max);
    EXPECT_EQ(view.GetComponent(previousId).next, max);
}

TEST_F(LinkedEntityListViewTest, CanAddAndRemoveInSameCommitUsingInsertAfterIndex)
{
    auto nextId = catalogue->CreateEntity();

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddInsertAfterIndexInstruction(0, nextId));
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(1, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(nextId).previous, max);
    EXPECT_EQ(view.GetComponent(nextId).next, max);
}

TEST_F(LinkedEntityListViewTest, CanRemoveAndAddInSameCommitUsingInsertAfterIndex)
{
    auto nextId = catalogue->CreateEntity();

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
        ASSERT_NO_THROW(view.AddInsertAfterIndexInstruction(0, nextId));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(1, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(nextId).previous, max);
    EXPECT_EQ(view.GetComponent(nextId).next, max);
}

TEST_F(LinkedEntityListViewTest, CanAddAndRemoveInSameCommitUsingInsertAtBack)
{
    auto nextId = catalogue->CreateEntity();

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddInsertAtBackInstruction(nextId));
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(1, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(nextId).previous, max);
    EXPECT_EQ(view.GetComponent(nextId).next, max);
}

TEST_F(LinkedEntityListViewTest, CanRemoveAndAddInSameCommitUsingInsertAtBack)
{
    auto nextId = catalogue->CreateEntity();

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
        ASSERT_NO_THROW(view.AddInsertAtBackInstruction(nextId));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(1, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(nextId).previous, max);
    EXPECT_EQ(view.GetComponent(nextId).next, max);
}

TEST_F(LinkedEntityListViewTest, CanAddAndRemoveInSameCommitUsingInsertAtFront)
{
    auto previousId = catalogue->CreateEntity();
    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddInsertAtFrontInstruction(previousId));
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(1, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(previousId).previous, max);
    EXPECT_EQ(view.GetComponent(previousId).next, max);
}

TEST_F(LinkedEntityListViewTest, CanRemoveAndAddInSameCommitUsingInsertAtFront)
{
    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
        ASSERT_NO_THROW(view.AddInsertAtFrontInstruction(catalogue->GetEntityHandleForAllocated(rootListId)));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(1, view.GetImmutableDataLength());
    EXPECT_EQ(view.GetComponent(rootListId).previous, max);
    EXPECT_EQ(view.GetComponent(rootListId).next, max);

    auto other = catalogue->CreateEntity();
    {
        LinkedEntityListView list(rootListId, *catalogue);
        ASSERT_NO_THROW(list.AddInsertAtBackInstruction(other));
        auto root = catalogue->GetEntityHandleForAllocated(rootListId);
        ASSERT_NO_THROW(list.AddRemoveNodeInstruction(root));
        ASSERT_NO_THROW(list.AddInsertAtFrontInstruction(root));
    }

    componentCache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{});
    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto updatedView = catalogue->GetComponentView<LinkedEntityListNodeComponent>();
    EXPECT_EQ(2, updatedView.GetImmutableDataLength());
    EXPECT_EQ(updatedView.GetComponent(rootListId).previous, max);
    EXPECT_EQ(updatedView.GetComponent(rootListId).next, other.Id);
    EXPECT_EQ(updatedView.GetComponent(other).previous, rootListId);
    EXPECT_EQ(updatedView.GetComponent(other).next, max);
}

TEST_F(LinkedEntityListViewTest, CanAddMultipleItemsAtTheBack)
{
    std::vector<EntityHandle> committedEntities{};

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);

        for (size_t i = 0; i < 10; i++)
        {
            auto id = catalogue->CreateEntity();
            ASSERT_NO_THROW(view.AddInsertAtBackInstruction(id));
            committedEntities.emplace_back(id);
        }
    }

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    auto [firstEntity, firstComponent] = *view.begin();
    LinkedEntityListView readList(firstEntity, *catalogue);
    auto firstNode = readList[0];
    auto rootListComponent = view.GetComponent(firstNode);

    EntityHandle previous = rootListComponent.previous;

    for (auto&& node : readList)
    {

        auto component = view.GetComponentUnsafe(node);

        if (node != firstNode)
        {
            EXPECT_EQ(node, previous);
        }

        previous = component.next;
    }
}

TEST_F(LinkedEntityListViewTest, CanAddMultipleItemsAtTheFront)
{
    std::vector<EntityHandle> committedEntities{};

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);

        for (size_t i = 0; i < 10; i++)
        {
            auto id = catalogue->CreateEntity();
            ASSERT_NO_THROW(view.AddInsertAtFrontInstruction(id));
            committedEntities.emplace_back(id);
        }
    }

    std::ranges::reverse(committedEntities);

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    auto [firstEntity, firstComponent] = *view.begin();
    LinkedEntityListView readList(firstEntity, *catalogue);
    auto firstNode = readList[0];
    auto rootListComponent = view.GetComponent(firstNode);

    EntityHandle previous = rootListComponent.previous;

    for (auto&& node : readList)
    {

        auto component = view.GetComponentUnsafe(node);

        if (node != firstNode)
        {
            EXPECT_EQ(node, previous);
        }

        previous = component.next;
    }
}

TEST_F(LinkedEntityListViewTest, CanAddMultipleItemsAtFrontAndRemoveEntities)
{
    std::vector<EntityHandle> committedEntities{};

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);

        for (size_t i = 0; i < 10; i++)
        {
            auto id = catalogue->CreateEntity();
            ASSERT_NO_THROW(view.AddInsertAtFrontInstruction(id));
            committedEntities.emplace_back(id);
        }

        view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId));
        view.AddRemoveNodeInstruction(committedEntities[2]);
        static_cast<void>(std::ranges::remove(committedEntities, committedEntities[2]));
    }

    std::ranges::reverse(committedEntities);

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    auto [firstEntity, firstComponent] = *view.begin();
    LinkedEntityListView readList(firstEntity, *catalogue);
    auto firstNode = readList[0];
    auto rootListComponent = view.GetComponent(firstNode);

    EntityHandle previous = rootListComponent.previous;

    for (auto&& node : readList)
    {

        auto component = view.GetComponentUnsafe(node);

        if (node != firstNode)
        {
            EXPECT_EQ(node, previous);
        }

        previous = component.next;
    }
}

TEST_F(LinkedEntityListViewTest, CanAddMultipleItemsAtBackAndRemoveEntities)
{
    std::vector<EntityHandle> committedEntities{};

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);

        for (size_t i = 0; i < 10; i++)
        {
            auto id = catalogue->CreateEntity();
            ASSERT_NO_THROW(view.AddInsertAtBackInstruction(id));
            committedEntities.emplace_back(id);
        }

        view.AddRemoveNodeInstruction(catalogue->GetEntityHandleForAllocated(rootListId));
        view.AddRemoveNodeInstruction(committedEntities[2]);
        static_cast<void>(std::ranges::remove(committedEntities, committedEntities[2]));
    }

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    auto [firstEntity, firstComponent] = *view.begin();
    LinkedEntityListView readList(firstEntity, *catalogue);
    auto firstNode = readList[0];
    auto rootListComponent = view.GetComponent(firstNode);

    EntityHandle previous = rootListComponent.previous;

    for (auto&& node : readList)
    {

        auto component = view.GetComponentUnsafe(node);

        if (node != firstNode)
        {
            EXPECT_EQ(node, previous);
        }

        previous = component.next;
    }
}

TEST_F(LinkedEntityListViewTest, CanClearAllNodesInListUsingClearAndAddRemoveNodeInstructionForAll)
{
    {
        LinkedEntityListView view(rootListId, *catalogue);
        view.ClearAndAddRemoveNodeInstructionForAll();
    }

    componentCache.GetComponentBuffer<LinkedEntityListNodeComponent>().PrepComponentBufferForFrame(
        std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(view.GetImmutableDataLength(), 0);
}

TEST_F(LinkedEntityListViewTest, CanClearAllNodesInListUsingClearAndAddRemoveNodeInstructionForAllWithPendingChanges)
{
    {
        LinkedEntityListView view(rootListId, *catalogue);

        for (size_t i = 0; i < 10; i++)
        {
            auto id = catalogue->CreateEntity();
            ASSERT_NO_THROW(view.AddInsertAtBackInstruction(id));
        }

        view.ClearAndAddRemoveNodeInstructionForAll();
    }

    componentCache.GetComponentBuffer<LinkedEntityListNodeComponent>().PrepComponentBufferForFrame(
        std::vector<EntityHandle>{});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto view = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(view.GetImmutableDataLength(), 0);
}

TEST_F(LinkedEntityListViewTest, CanMakeLongerListThenRemoveEntryAndGetValidShorterList)
{
    std::vector<EntityHandle> committedEntities{};

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);

        for (size_t i = 0; i < 10; i++)
        {
            auto id = catalogue->CreateEntity();
            ASSERT_NO_THROW(view.AddInsertAtFrontInstruction(id));
            committedEntities.emplace_back(id);
        }
    }

    componentCache.GetComponentBuffer<LinkedEntityListNodeComponent>().PrepComponentBufferForFrame({});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto bufferView = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    ASSERT_EQ(bufferView.GetImmutableDataLength(), committedEntities.size() + 1);

    // scope for auto commit/delete.
    {
        LinkedEntityListView view(rootListId, *catalogue);
        ASSERT_NO_THROW(view.AddRemoveNodeInstruction(committedEntities.at(0)));
    }

    componentCache.GetComponentBuffer<LinkedEntityListNodeComponent>().PrepComponentBufferForFrame({});

    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);
    auto viewTwo = catalogue->GetComponentView<LinkedEntityListNodeComponent>();

    EXPECT_EQ(viewTwo.GetImmutableDataLength(), committedEntities.size()); // since we have removed 1 this should work

    EXPECT_NO_THROW(for (auto [ent, comp] : viewTwo) {
        unused(ent);
        unused(comp);
    }

    );
}

TEST_F(LinkedEntityListViewTest, BidirectionalIteratorTraversesFromEnd)
{
    auto second = catalogue->CreateEntity();
    auto third = catalogue->CreateEntity();

    {
        LinkedEntityListView view(rootListId, *catalogue);
        view.AddInsertAtBackInstruction(second);
        view.AddInsertAtBackInstruction(third);
    }

    componentCache.GetComponentBuffer<LinkedEntityListNodeComponent>().PrepComponentBufferForFrame({});
    delete catalogue;
    catalogue = new Catalogue(0, systemScheduler);

    LinkedEntityListView view(second.Id, *catalogue);
    auto it = view.end();

    EXPECT_EQ(*--it, third);
    EXPECT_EQ(*it--, third);
    EXPECT_EQ(*it, second);
    EXPECT_EQ(*--it, rootListId);
    EXPECT_EQ(it, view.begin());
    EXPECT_EQ(*it++, rootListId);
    EXPECT_EQ(*it, second);
}
