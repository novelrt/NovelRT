// Copyright © Matt Jones and Contributors. Licensed under the MIT License (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentBufferMemoryContainer.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Exceptions/InvalidOperationException.hpp>
#include <array>
#include <atomic>
#include <gtest/gtest.h>

using namespace NovelRT;
using namespace NovelRT::Ecs;

TEST(ComponentBufferTest, PrepComponentBuffersForFrameDoesNotThrow)
{
    EXPECT_NO_THROW(
        ComponentBuffer<int32_t>(1, -1, "THROW_AWAY").PrepComponentBufferForFrame(std::vector<EntityHandle>{}));
}

TEST(ComponentBufferTest, GetDeleteInstructionStateReturnsCorrectState)
{
    EXPECT_EQ(ComponentBuffer<int32_t>(1, -1, "THROW_AWAY").GetDeleteInstructionState(), -1);
}

TEST(ComponentBufferTest, GetComponentUnsafeGetsComponentWithValidKey)
{
    auto buffer = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");
    buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), 10);
    buffer.PrepComponentBufferForFrame(std::vector<EntityHandle>{});

    ASSERT_EQ(buffer.GetImmutableDataLength(), 1);
    ASSERT_TRUE(buffer.HasComponent(EntityHandle(0, 0)));
    EXPECT_EQ(buffer.GetComponentUnsafe(EntityHandle(0, 0)), 10);
}

TEST(ComponentBufferTest, PushComponentUpdateInstructionAddsNewEntryCorrectly)
{
    auto buffer = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");
    buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), 10);
    buffer.PrepComponentBufferForFrame(std::vector<EntityHandle>{});

    ASSERT_EQ(buffer.GetImmutableDataLength(), 1);
    ASSERT_TRUE(buffer.HasComponent(EntityHandle(0, 0)));
    EXPECT_EQ(buffer.GetComponent(EntityHandle(0, 0)), 10);
}

TEST(ComponentBufferTest, PushComponentUpdateInstructionUpdatesExistingEntryCorrectly)
{
    auto buffer = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");
    buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), 10);
    buffer.PrepComponentBufferForFrame(std::vector<EntityHandle>{});
    buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), 10);
    buffer.PrepComponentBufferForFrame(std::vector<EntityHandle>{});

    ASSERT_EQ(buffer.GetImmutableDataLength(), 1);
    EXPECT_EQ(buffer.GetComponent(EntityHandle(0, 0)), 20);
}

TEST(ComponentBufferTest, PushComponentUpdateInstructionRemovesEntryCorrectly)
{
    auto buffer = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");
    buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), 10);
    buffer.PrepComponentBufferForFrame(std::vector<EntityHandle>{});
    buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), -1);
    buffer.PrepComponentBufferForFrame(std::vector<EntityHandle>{});

    EXPECT_EQ(buffer.GetImmutableDataLength(), 0);
}

TEST(ComponentBufferTest, PushComponentAssignmentInstructionReplacesStateOnNextFrame)
{
    auto buffer = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");
    const EntityHandle entity{7, 3};

    buffer.PushComponentAssignmentInstruction(0, entity, 5);
    EXPECT_FALSE(buffer.HasComponent(entity));
    buffer.PrepComponentBufferForFrame({});
    ASSERT_TRUE(buffer.HasComponent(entity));
    EXPECT_EQ(buffer.GetComponent(entity), 5);

    buffer.PushComponentAssignmentInstruction(0, entity, 10);
    buffer.PushComponentAssignmentInstruction(0, entity, 20);
    EXPECT_EQ(buffer.GetComponent(entity), 5);
    buffer.PrepComponentBufferForFrame({});
    EXPECT_EQ(buffer.GetComponent(entity), 20);

    buffer.PushComponentAssignmentInstruction(0, entity, buffer.GetDeleteInstructionState());
    buffer.PrepComponentBufferForFrame({});
    EXPECT_FALSE(buffer.HasComponent(entity));
}

TEST(ComponentBufferTest, PushComponentAssignmentInstructionRejectsInvalidPoolId)
{
    auto buffer = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");

    EXPECT_THROW(buffer.PushComponentAssignmentInstruction(1, EntityHandle(0, 0), 10), std::out_of_range);
    buffer.PrepComponentBufferForFrame({});
    EXPECT_EQ(buffer.GetImmutableDataLength(), 0);
}

TEST(ComponentBufferTest, ForRangeSupportWorksCorrectly)
{
    auto buffer = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");
    buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), 10);
    buffer.PushComponentUpdateInstruction(0, EntityHandle(1, 0), 10);
    buffer.PushComponentUpdateInstruction(0, EntityHandle(2, 0), 10);
    buffer.PrepComponentBufferForFrame(std::vector<EntityHandle>{});

    for (auto [entity, intComponent] : buffer)
    {
        EXPECT_EQ(intComponent, 10);
    }
}

TEST(ComponentBufferTest, IteratorReturnsCorrectHandlesAndValuesForDifferentGenerations)
{
    auto buffer = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");
    const EntityHandle first{42, 3};
    const EntityHandle nextGeneration{42, 4};

    buffer.PushComponentUpdateInstruction(0, first, 10);
    buffer.PushComponentUpdateInstruction(0, nextGeneration, 20);
    buffer.PrepComponentBufferForFrame({});

    ASSERT_EQ(buffer.GetImmutableDataLength(), 2);
    EXPECT_EQ(buffer.GetComponent(first), 10);
    EXPECT_EQ(buffer.GetComponent(nextGeneration), 20);

    auto it = buffer.begin();
    auto [firstKey, firstValue] = *it;
    ++it;
    auto [secondKey, secondValue] = *it;
    EXPECT_EQ(firstKey, first);
    EXPECT_EQ(firstValue, 10);
    EXPECT_EQ(secondKey, nextGeneration);
    EXPECT_EQ(secondValue, 20);
}

TEST(ComponentBufferTest, ConcurrentAccessWorksCorrectly)
{
    auto container = ComponentBuffer<int32_t>(2, -1, "THROW_AWAY");

    for (size_t i = 0; i < 2000; i++)
    {
        container.PushComponentUpdateInstruction(0, EntityHandle(i, 0), 10);
    }

    container.PrepComponentBufferForFrame(std::vector<EntityHandle>{});

    std::thread threadOne(
        [&]()
        {
            for (size_t i = 0; i < 2000; i++)
            {
                container.PushComponentUpdateInstruction(0, EntityHandle(i, 0), 10);
            }
        });

    std::thread threadTwo(
        [&]()
        {
            for (size_t i = 0; i < 2000; i++)
            {
                container.PushComponentUpdateInstruction(1, EntityHandle(i, 0), 10);
            }
        });

    threadOne.join();
    threadTwo.join();

    container.PrepComponentBufferForFrame(std::vector<EntityHandle>{});

    for (auto [entity, intComponent] : container)
    {
        EXPECT_EQ(intComponent, 30);
    }
}

TEST(ComponentBufferTest, CanAccessValidUnderlyingContainer)
{
    auto container = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");

    for (size_t i = 0; i < 10; i++)
    {
        container.PushComponentUpdateInstruction(0, EntityHandle(i, 0), 10);
    }

    EXPECT_EQ(container.GetUnderlyingContainer()->GetImmutableDataLength(), container.GetImmutableDataLength());
}

TEST(ComponentBufferTest, TypeWithoutMergeOperatorSupportsAssignmentOnly)
{
    using Component = std::array<int32_t, 1>;
    auto buffer = ComponentBuffer<Component>(1, Component{-1}, "THROW_AWAY");

    EXPECT_THROW(buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), Component{10}),
                 Exceptions::InvalidOperationException);

    Component state{10};
    buffer.PushComponentAssignmentInstruction(0, EntityHandle(0, 0), state);
    buffer.PrepComponentBufferForFrame({});

    EXPECT_EQ(buffer.GetComponent(EntityHandle(0, 0)), state);

    state = Component{3};
    buffer.PushComponentAssignmentInstruction(0, EntityHandle(0, 0), state);
    buffer.PrepComponentBufferForFrame({});

    EXPECT_EQ(buffer.GetComponent(EntityHandle(0, 0)), state);
}

TEST(ComponentBufferTest, TypeWithoutAssignmentOperatorSupportsMergeOnly)
{
    struct MergeOnlyComponent
    {
        int32_t value;

        explicit MergeOnlyComponent(int32_t initialValue) : value(initialValue)
        {
        }

        MergeOnlyComponent(const MergeOnlyComponent&) = default;
        MergeOnlyComponent& operator=(const MergeOnlyComponent&) = delete;

        void operator+=(const MergeOnlyComponent& update)
        {
            value += update.value;
        }

        bool operator==(const MergeOnlyComponent&) const = default;
    };

    auto buffer = ComponentBuffer<MergeOnlyComponent>(1, MergeOnlyComponent{-1}, "THROW_AWAY");
    MergeOnlyComponent state{10};

    EXPECT_THROW(buffer.PushComponentAssignmentInstruction(0, EntityHandle(0, 0), state),
                 Exceptions::InvalidOperationException);

    buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), state);
    buffer.PrepComponentBufferForFrame({});
    buffer.PushComponentUpdateInstruction(0, EntityHandle(0, 0), state);
    buffer.PrepComponentBufferForFrame({});

    EXPECT_EQ(buffer.GetComponent(EntityHandle(0, 0)).value, 20);
}

TEST(ComponentBufferTest, AssignmentFlagsFollowDenseOrderAndResetBetweenFrames)
{
    auto container = ComponentBuffer<int32_t>(1, -1, "THROW_AWAY");
    int32_t initial = 5;

    container.PushComponentUpdateInstruction(0, EntityHandle(7, 0), initial);
    container.PushComponentUpdateInstruction(0, EntityHandle(2, 0), initial);
    container.PrepComponentBufferForFrame({});

    int32_t update = 3;
    int32_t assignment = 10;

    container.PushComponentUpdateInstruction(0, EntityHandle(7, 0), update);
    container.PushComponentUpdateInstruction(0, EntityHandle(2, 0), update);
    container.PushComponentAssignmentInstruction(0, EntityHandle(2, 0), assignment);
    container.PrepComponentBufferForFrame({});

    EXPECT_EQ(container.GetComponent(EntityHandle(7, 0)), 8);
    EXPECT_EQ(container.GetComponent(EntityHandle(2, 0)), 10);

    container.PushComponentUpdateInstruction(0, EntityHandle(2, 0), update);
    container.PushComponentUpdateInstruction(0, EntityHandle(7, 0), update);
    container.PrepComponentBufferForFrame({});

    EXPECT_EQ(container.GetComponent(EntityHandle(2, 0)), 13);
    EXPECT_EQ(container.GetComponent(EntityHandle(7, 0)), 11);
}
