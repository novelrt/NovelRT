// Copyright © Matt Jones and Contributors. Licensed under the MIT License (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentCache.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Exceptions/InvalidOperationException.hpp>
#include <array>
#include <gtest/gtest.h>

using namespace NovelRT;
using namespace NovelRT::Ecs;

namespace
{
    template<typename T>
    concept BufferCanUpdate = requires(ComponentBuffer<T>& buffer, EntityHandle entity, T value)
    {
        buffer.PushComponentUpdateInstruction(0, entity, value);
    };

    template<typename T>
    concept BufferCanAssign = requires(ComponentBuffer<T>& buffer, EntityHandle entity, T value)
    {
        buffer.PushComponentAssignmentInstruction(0, entity, value);
    };
}

class ComponentCacheTest : public testing::Test
{
public:
    ComponentCache cache = ComponentCache(1);

protected:
    void SetUp() override
    {
        cache = ComponentCache(1);
    }
};

TEST_F(ComponentCacheTest, RegisterComponentTypeDoesNotThrow)
{
    EXPECT_NO_THROW(cache.RegisterComponentType<int32_t>("THROW_AWAY"));
}

TEST_F(ComponentCacheTest, GetComponentBufferReturnsValidBuffer)
{
    cache.RegisterComponentType<int32_t>("THROW_AWAY");
    auto buffer = cache.GetComponentBuffer<int32_t>();

    buffer->PushComponentUpdateInstruction(0, EntityHandle(0, 0), 10);
    buffer->PrepComponentBufferForFrame(std::vector<EntityHandle>{});

    for (auto [entity, component] : *buffer)
    {
        EXPECT_EQ(component, 10);
    }
}

TEST_F(ComponentCacheTest, PrepAllBuffersForNextFrameUpdatesEntitiesCorrectly)
{
    cache.RegisterComponentType<int32_t>("THROW_AWAY");
    auto buffer = cache.GetComponentBuffer<int32_t>();

    buffer->PushComponentUpdateInstruction(0, EntityHandle(0, 0), 10);

    ASSERT_NO_THROW(cache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{}));
    ASSERT_EQ(buffer->GetComponent(EntityHandle(0, 0)), 10);

    ASSERT_NO_THROW(cache.PrepAllBuffersForNextFrame(std::vector<EntityHandle>{EntityHandle(0, 0)}));

    EXPECT_EQ(buffer->GetImmutableDataLength(), 0);
}

TEST_F(ComponentCacheTest, RegisterComponentTypeWithoutMergeOperatorSupportsAssignmentOnly)
{
    using Component = std::array<int32_t, 1>;

    cache.RegisterComponentType<Component>("THROW_AWAY");
    auto buffer = cache.GetComponentBuffer<Component>();

    static_assert(!BufferCanUpdate<Component>);
    static_assert(BufferCanAssign<Component>);

    Component state{10};

    buffer->PushComponentAssignmentInstruction(0, EntityHandle(0, 0), state);
    cache.PrepAllBuffersForNextFrame({});

    EXPECT_EQ(buffer->GetComponent(EntityHandle(0, 0)), state);

    state = Component{3};
    buffer->PushComponentAssignmentInstruction(0, EntityHandle(0, 0), state);
    cache.PrepAllBuffersForNextFrame({});

    EXPECT_EQ(buffer->GetComponent(EntityHandle(0, 0)), state);
}
