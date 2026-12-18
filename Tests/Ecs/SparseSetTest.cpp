// Copyright © Matt Jones and Contributors. Licensed under the MIT License (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/EcsUtils.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Ecs/SparseSetMemoryContainer.hpp>
#include <NovelRT/Exceptions/DuplicateKeyException.hpp>
#include <NovelRT/Exceptions/KeyNotFoundException.hpp>
#include <NovelRT/Maths/GeoVector3F.hpp>
#include <atomic>
#include <gtest/gtest.h>
#include <limits>

using namespace NovelRT;
using namespace NovelRT::Ecs;

TEST(SparseSetTest, InsertAndRetrieveAdjacentEntityHandlesWorksCorrectly)
{
    SparseSet<EntityHandle, int32_t> testSet;
    constexpr EntityHandle first{42, 7};
    constexpr EntityHandle next{43, 7};
    constexpr EntityHandle maximum{0xFFFFFFFFULL, 0xFFFFFFFFULL};
    constexpr size_t firstKey = static_cast<size_t>(first);

    EXPECT_EQ(firstKey, (size_t{7} << 32) | size_t{42});
    EXPECT_EQ(static_cast<size_t>(next), firstKey + 1);
    EXPECT_EQ(EntityHandle(firstKey), first);
    EXPECT_EQ(EntityHandle(static_cast<size_t>(maximum)), maximum);

    testSet.Insert(first, 10);
    testSet.Insert(next, 20);
    testSet.Insert(maximum, 30);

    ASSERT_EQ(testSet.Length(), 3);
    ASSERT_TRUE(testSet.ContainsKey(first));
    ASSERT_TRUE(testSet.ContainsKey(next));
    ASSERT_TRUE(testSet.ContainsKey(maximum));
    EXPECT_EQ(testSet[first], 10);
    EXPECT_EQ(testSet[next], 20);
    EXPECT_EQ(testSet[maximum], 30);
}

TEST(SparseSetTest, EntityHandlesWithDifferentGenerationsAreStoredAndRemovedSeparately)
{
    SparseSet<EntityHandle, int32_t> testSet;
    const EntityHandle handles[] = {{42, 3}, {42, 4}};
    const int32_t values[] = {10, 20};

    ASSERT_EQ(testSet.TryInsert(handles[0], values[0]), SparseSetInsertResult::Inserted);
    ASSERT_EQ(testSet.TryInsert(handles[1], values[1]), SparseSetInsertResult::Inserted);
    EXPECT_EQ(testSet.TryInsert(handles[0], values[1]), SparseSetInsertResult::AlreadyExists);
    ASSERT_EQ(testSet.Length(), 2);
    EXPECT_EQ(testSet.CopyKeyBasedOnDenseIndex(0), handles[0]);
    EXPECT_EQ(testSet.CopyKeyBasedOnDenseIndexUnsafe(1), handles[1]);

    size_t index = 0;
    for (auto [key, value] : testSet)
    {
        ASSERT_LT(index, size_t{2});
        EXPECT_EQ(key, handles[index]);
        EXPECT_EQ(value, values[index]);
        ++index;
    }
    EXPECT_EQ(index, 2);

    testSet.Remove(handles[0]);
    EXPECT_FALSE(testSet.ContainsKey(handles[0]));
    ASSERT_TRUE(testSet.ContainsKey(handles[1]));
    EXPECT_EQ(testSet[handles[1]], values[1]);
    EXPECT_TRUE(testSet.TryRemove(handles[1]));
    EXPECT_FALSE(testSet.TryRemove(handles[1]));
    EXPECT_EQ(testSet.Length(), 0);
}

TEST(SparseSetTest, InsertDoesNotThrowWhenAddingValidItemToCollection)
{
    SparseSet<Atom, int32_t> testSet;

    EXPECT_NO_THROW(testSet.Insert(Atom(0), 1));
}

TEST(SparseSetTest, InsertThrowsWhenDuplicateKeyIsAddedToCollection)
{
    SparseSet<Atom, int32_t> testSet;

    ASSERT_NO_THROW(testSet.Insert(Atom(0), 1));

    EXPECT_THROW(testSet.Insert(Atom(0), 1), std::exception);
}

TEST(SparseSetTest, TryInsertReturnsDetailedResults)
{
    SparseSet<Atom, int32_t> testSet;

    static_assert(noexcept(testSet.TryInsert(0, 10)));

    EXPECT_EQ(testSet.TryInsert(0, 10), SparseSetInsertResult::Inserted);
    EXPECT_EQ(testSet.TryInsert(0, 20), SparseSetInsertResult::AlreadyExists);
    EXPECT_EQ(testSet.TryInsert(std::numeric_limits<Atom>::max(), 30), SparseSetInsertResult::Inserted);

    EXPECT_EQ(testSet.Length(), 2);
    EXPECT_EQ(testSet[0], 10);
    EXPECT_EQ(testSet[std::numeric_limits<Atom>::max()], 30);
}

TEST(SparseSetTest, RemoveDoesNotThrowWhenRemovingValidItemFromCollection)
{
    SparseSet<Atom, int32_t> testSet;

    ASSERT_NO_THROW(testSet.Insert(Atom(0), 1));

    EXPECT_NO_THROW(testSet.Remove(Atom(0)));
}

TEST(SparseSetTest, RemoveDoesThrowWhenRemovingNonexistentKeyFromCollection)
{
    SparseSet<Atom, int32_t> testSet;

    ASSERT_NO_THROW(testSet.Insert(Atom(0), 1));
    ASSERT_NO_THROW(testSet.Remove(Atom(0)));

    EXPECT_THROW(testSet.Remove(Atom(0)), std::exception);
}

TEST(SparseSetTest, InsertInsertsValidItemCorrectly)
{
    SparseSet<Atom, int32_t> testSet;

    ASSERT_NO_THROW(testSet.Insert(Atom(0), 1));

    EXPECT_EQ(testSet[Atom(0)], 1);
}

TEST(SparseSetTest, RemoveUpdatesSetCorrectlyAfterRemovingElement)
{
    SparseSet<Atom, int32_t> testSet;

    ASSERT_NO_THROW(testSet.Insert(Atom(0), 1));
    ASSERT_NO_THROW(testSet.Insert(Atom(1), 1));
    ASSERT_NO_THROW(testSet.Remove(Atom(0)));

    EXPECT_EQ(testSet[Atom(1)], 1);
}

TEST(SparseSetTest, CanIterateAndModifyDenseData)
{
    SparseSet<Atom, int32_t> testSet;

    ASSERT_NO_THROW(testSet.Insert(Atom(0), 1));
    ASSERT_NO_THROW(testSet.Insert(Atom(1), 1));
    ASSERT_NO_THROW(testSet.Insert(Atom(2), 1));
    ASSERT_NO_THROW(testSet.Insert(Atom(3), 1));

    for (auto [i, j] : testSet)
    {
        j = 10;
    }

    for (auto&& [i, j] : testSet)
    {
        EXPECT_EQ(j, 10);
    }
}

TEST(SparseSetTest, CanUseStruct)
{
    struct MyAwesomeStruct
    {
        int32_t fieldOne = 1;
        void* fieldTwo = nullptr;
        bool fieldThree = false;
        Maths::GeoVector3F fieldFour = Maths::GeoVector3F::One();
    };

    SparseSet<Atom, MyAwesomeStruct> testSet{};

    testSet.Insert(0, MyAwesomeStruct{});

    EXPECT_EQ(testSet[0].fieldOne, 1);
    EXPECT_EQ(testSet[0].fieldFour, Maths::GeoVector3F::One());

    for (auto [entity, component] : testSet)
    {
        EXPECT_EQ(component.fieldOne, 1);
        EXPECT_EQ(component.fieldFour, Maths::GeoVector3F::One());
    }
}
