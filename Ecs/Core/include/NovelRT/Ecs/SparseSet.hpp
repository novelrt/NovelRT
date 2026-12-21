#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Exceptions/DuplicateKeyException.hpp>
#include <NovelRT/Exceptions/InvalidOperationException.hpp>
#include <NovelRT/Exceptions/KeyNotFoundException.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <utility>
#include <vector>

namespace NovelRT::Ecs
{
    enum class SparseSetInsertResult : uint8_t
    {
        Inserted,
        AlreadyExists,
        AllocationFailed,
        CopyValidationFailed,
        U nknownFailure
    };

    /**
     * @brief A custom sparse set implementation designed at storing small, blittable types.
     *
     * Please note that this storage type assumes that the component in question is a simple struct at all times.
     * The value type should not be massively complex as there may be many copy instructions that are not SIMDifiable if
     * the type is too complicated. The type TValue of the SparseSet must be trivially copyable as defined by the C++
     * language reference. This is due to the internal language binding mechanisms of NovelRT, and is enforced by a
     * check against std::is_trivally_copyable.
     *
     * @tparam TKey The type to use for the Key.
     * @tparam TValue The type to use for the value.
     */
    template<typename TKey, typename TValue>
    class SparseSet
    {
    private:
        struct SparsePage
        {
            static constexpr size_t Size = std::bit_floor(1024ULL / sizeof(TKey));

            static_assert(Size > 0, "Key datatype is too large for proper paging");

            static constexpr int32_t BitCount = std::countr_zero(Size);
            static constexpr size_t EntityIndexMask = Size - 1;

            std::array<size_t, Size> Data;

            // Both of these values are INCLUSIVE
            size_t MinimumPageValue;
            size_t MaximumPageValue;
        };

        std::vector<TKey> _dense;
        std::map<size_t, std::unique_ptr<SparsePage>> _sparse;
        std::vector<TValue> _data;

        mutable SparsePage* _lastAccessedPagePtr;
        mutable size_t _lastAccessedPageIndex;

        [[nodiscard]] static constexpr size_t GetPageIndex(TKey key)
        {
            return static_cast<size_t>(key) >> SparsePage::BitCount;
        }

        [[nodiscard]] SparsePage* GetLastPageAccessedIfValid(TKey key) const noexcept
        {
            {
                const size_t pageIndex = GetPageIndex(key);

                if (_lastAccessedPagePtr != nullptr && _lastAccessedPageIndex == pageIndex)
                {
                    return _lastAccessedPagePtr;
                }

                return nullptr;
            }
        }

        [[nodiscard]] SparsePage* GetPageForKeyIfExists(TKey key) const noexcept
        {
            SparsePage* pagePtr = GetLastPageAccessedIfValid(key);

            if (pagePtr == nullptr && ContainsKey(key))
            {
                pagePtr = _sparse.at(GetPageIndex(key)).get();
            }

            return pagePtr;
        }

        [[nodiscard]] static constexpr size_t GetIndexInSparsePage(TKey key)
        {
            return static_cast<size_t>(key) & SparsePage::EntityIndexMask;
        }

        // TODO: I have no clue if this can be simplified. This should carry over the
        // same error handling semantics though, mostly. - Matt J.
        void InsertInternal(TKey key, TValue&& value)
        {
            // This is ignoring GetPageForKeyIfExists because in the event that
            // we need to actually create the page, we need to act on that information.
            // Best to just checked for cached and then do try_emplace.
            SparsePage* pagePtr = GetLastPageAccessedIfValid(key);

            const size_t pageIndex = GetPageIndex(key);
            bool newPageCreated = false;
            auto it = _sparse.end();

            if (pagePtr == nullptr)
            {
                const size_t minValue = SparsePage::Size * pageIndex;
                const size_t maxValue =
                    minValue + std::min(SparsePage::Size - size_t(1), std::numeric_limits<size_t>::max() - minValue);

                auto newPage = std::make_unique<SparsePage>();
                newPage->MinimumPageValue = minValue;
                newPage->MaximumPageValue = maxValue;

                auto [localIt, didInsert] = _sparse.try_emplace(pageIndex, std::move(newPage));

                it = localIt;
                newPageCreated = didInsert;
                pagePtr = it->second.get();
            }

            const size_t originalDenseSize = _dense.size();
            const size_t originalDataSize = _data.size();

            if (originalDenseSize == _dense.max_size() || (originalDenseSize + 1 > _data.max_size()))
            {
                throw std::length_error("The sparse set insertion exceeds storage capacity.");
            }

            _dense.push_back(key);
            _data.resize(_data.size() + 1ULL);

            const auto restoreInsertionState = [&]() noexcept
            {
                _data.resize(originalDataSize);
                _dense.resize(originalDenseSize);

                if (newPageCreated)
                {
                    _sparse.erase(it);
                }
            };

            try
            {
                _data.back() = std::move(value);
            }
            catch (const std::bad_alloc&)
            {
                restoreInsertionState();
                throw;
            }

            // we now add 1 here because 0 is a sentinel value. We account for this elsewhere.
            // Yes I know it's brittle but I literally could not think of another way to do this
            // right now that I didn't completely despise. - Matt J.

            pagePtr->Data[GetIndexInSparsePage(key)] = originalDenseSize + 1;

            _lastAccessedPageIndex = pageIndex;
            _lastAccessedPagePtr = pagePtr;
        }

    public:
        /**
         * @brief A non const iterator for traversing the keys and values of this particular SparseSet as tuple pairs.
         *
         */
        class Iterator
        {
        public:
            using iterator_category = std::forward_iterator_tag;
            using difference_type = std::ptrdiff_t;
            using value_type = std::pair<TKey, TValue>;
            using pointer = std::tuple<typename std::vector<TKey>::iterator, typename std::vector<TValue>::iterator>;
            using reference = std::pair<TKey, TValue&>;

        private:
            pointer _ptr;

        public:
            explicit Iterator(pointer ptr) noexcept : _ptr(std::move(ptr))
            {
            }

            reference operator*() const
            {
                return reference{*std::get<0>(_ptr), *std::get<1>(_ptr)};
            }

            pointer operator->()
            {
                return _ptr;
            }

            Iterator& operator++()
            {
                std::get<0>(_ptr)++;
                std::get<1>(_ptr)++;
                return *this;
            }

            Iterator operator++(int)
            {
                Iterator tmp = *this;
                ++(*this);
                return tmp;
            }

            friend bool operator==(const Iterator& lhs, const Iterator& rhs)
            {
                return std::get<0>(lhs._ptr) == std::get<0>(rhs._ptr);
            }

            friend bool operator!=(const Iterator& lhs, const Iterator& rhs)
            {
                return std::get<0>(lhs._ptr) != std::get<0>(rhs._ptr);
            }
        };

        /**
         * @brief A const iterator for traversing the keys and values of this particular SparseSet as tuple pairs in a
         * read-only fashion.
         *
         */
        class ConstIterator
        {
        public:
            using iterator_category = std::forward_iterator_tag;
            using difference_type = std::ptrdiff_t;
            using value_type = std::pair<TKey, TValue>;
            using pointer =
                std::tuple<typename std::vector<TKey>::const_iterator, typename std::vector<TValue>::const_iterator>;
            using reference = std::pair<TKey, const TValue&>;

        private:
            pointer _ptr;

        public:
            explicit ConstIterator(pointer ptr) noexcept : _ptr(std::move(ptr))
            {
            }

            reference operator*() const
            {
                return reference{*std::get<0>(_ptr), *std::get<1>(_ptr)};
            }

            pointer operator->()
            {
                return _ptr;
            }

            const ConstIterator& operator++()
            {
                std::get<0>(_ptr)++;
                std::get<1>(_ptr)++;
                return *this;
            }

            ConstIterator operator++(int)
            {
                ConstIterator tmp = *this;
                ++(*this);
                return tmp;
            }

            friend bool operator==(const ConstIterator& lhs, const ConstIterator& rhs)
            {
                return std::get<0>(lhs._ptr) == std::get<0>(rhs._ptr);
            }

            friend bool operator!=(const ConstIterator& lhs, const ConstIterator& rhs)
            {
                return std::get<0>(lhs._ptr) != std::get<0>(rhs._ptr);
            }
        };

        /**
         * @brief Constructs a new instance of SparseSet with the given type parameters.
         *
         */
        SparseSet() noexcept : _lastAccessedPagePtr(nullptr), _lastAccessedPageIndex(0ULL)
        {
            static_assert(std::is_trivially_copyable_v<TValue>,
                          "Value type must be trivially copyable for use with a SparseSet. See the documentation for "
                          "more information.");
        }

        /**
         * @brief Inserts a new key with paired with an initial value into the set. All keys must be unique.
         *
         * @param key The new key to insert.
         * @param value The initial value to associate with the key.
         *
         * @exception Exceptions::DuplicateKeyException when a duplicate key is provided.
         * @exception std::bad_alloc if there is no memory left to allocate from the system to this SparseSet.
         */
        void Insert(TKey key, TValue value)
        {
            if (ContainsKey(key))
            {
                throw Exceptions::DuplicateKeyException();
            }

            InsertInternal(key, std::move(value));
        }

        /**
         * @brief Attempts to insert a new key paired with an initial value into the set. All keys must be unique.
         *
         * @param key The new key to insert.
         * @param value The initial value to associate with the key.
         *
         * @return Inserted on success, AlreadyExists for duplicate keys, AllocationFailed on allocation failure,
         * CopyValidationFailed when Memory::Copy rejects the payload, or UnknownFailure for unclassified errors.
         * Unsuccessful insertions preserves the existing state.
         */
        [[nodiscard]] SparseSetInsertResult TryInsert(TKey key, TValue value) noexcept
        {
            if (ContainsKey(key))
            {
                return SparseSetInsertResult::AlreadyExists;
            }

            try
            {
                InsertInternal(key, std::move(value));
                return SparseSetInsertResult::Inserted;
            }
            catch (const std::bad_alloc&)
            {
                return SparseSetInsertResult::AllocationFailed;
            }
            catch (const Exceptions::InvalidOperationException&)
            {
                return SparseSetInsertResult::CopyValidationFailed;
            }
            catch (...)
            {
                return SparseSetInsertResult::UnknownFailure;
            }
        }

        /**
         * @brief Removes a given key and its associated value from the set.
         *
         * @param key The key to remove.
         *
         * @exception Exceptions::KeyNotFoundException if the key is not present within the SparseSet.
         */
        void Remove(TKey key)
        {
            SparsePage* pagePtr = GetPageForKeyIfExists(key);

            if (pagePtr == nullptr)
            {
                throw Exceptions::KeyNotFoundException();
            }

            std::array<size_t, SparsePage::Size>& pageData = pagePtr->Data;
            const size_t pageOffset = GetIndexInSparsePage(key);
            if (pageData[pageOffset] == 0)
            {
                throw Exceptions::KeyNotFoundException();
            }

            const size_t denseIndex = pageData[pageOffset] - 1ULL;

            pageData[pageOffset] = 0ULL;

            if (std::ranges::all_of(pageData, [](size_t x) { return x == 0; }))
            {
                _sparse.erase(GetPageIndex(key));
                _lastAccessedPagePtr = nullptr;
                _lastAccessedPageIndex = 0ULL;
            }

            // reworked the insane data aligning/ordering logic from the first implementation of this to be easier to
            // maintain now we have pages. I was definitely a bit stupid when I wrote this the first time. - Matt J.

            // since all the logic is typed now and dense runs alongside data, the indices should be the same.
            // If they're not, god help you. :)
            _dense.erase(_dense.begin() + static_cast<typename std::vector<TKey>::difference_type>(denseIndex));
            _data.erase(_data.begin() + static_cast<typename std::vector<TValue>::difference_type>(denseIndex));

            const size_t removedStoredIndex = denseIndex + 1;

            for (auto& [_, page] : _sparse)
            {
                for (size_t& storedIndex : page->Data)
                {
                    if (storedIndex > removedStoredIndex)
                    {
                        --storedIndex;
                    }
                }
            }
        }

        /**
         * @brief Attempts to remove the given key from the SparseSet with additional safety checks to ensure it is an
         * exceptionless operation.
         *
         * @param key The key to remove.
         * @return true if the key was successfully removed.
         * @return false if SparseSet::ContainsKey returns false.
         */
        bool TryRemove(TKey key) noexcept
        {
            if (!ContainsKey(key))
            {
                return false;
            }

            try
            {
                Remove(key);
                return true;
            }
            catch (const std::exception&)
            {
                return false;
            }
        }

        /**
         * @brief Erases all data from the SparseSet.
         *
         */
        void Clear() noexcept
        {
            _dense.clear();
            _sparse.clear();
            _data.clear();
            _lastAccessedPageIndex = 0ULL;
            _lastAccessedPagePtr = nullptr;
        }

        /**
         * @brief Checks if the key is present within the SparseSet.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @param key The key to look for.
         * @return true if the key is present.
         * @return false if the key was not found.
         */
        [[nodiscard]] bool ContainsKey(TKey key) const noexcept
        {
            const size_t pageIndex = GetPageIndex(key);
            const size_t keyIndex = GetIndexInSparsePage(key);

            const auto it = _sparse.find(pageIndex);

            const bool isNotAtEnd = it != _sparse.end();

            if (isNotAtEnd)
            {
                _lastAccessedPageIndex = pageIndex;
                _lastAccessedPagePtr = it->second.get();
            }

            return isNotAtEnd && it->second->Data[keyIndex] != 0ULL;
        }

        size_t GetDenseIndex(TKey key) const
        {
            if (!ContainsKey(key))
            {
                throw Exceptions::KeyNotFoundException();
            }

            SparsePage* pagePtr = GetLastPageAccessedIfValid(key);

            if (pagePtr == nullptr)
            {
                pagePtr = _sparse.at(GetPageIndex(key)).get();
            }

            const auto& pageData = pagePtr->Data;

            return pageData[GetIndexInSparsePage(key)] - 1ULL;
        }

        /**
         * @brief Copies the key out of the sparse set at the given dense index.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @param denseIndex The location in the dense data to copy from.
         * @return The key at the specified dense location.
         *
         * @exception std::out_of_range if the specified dense index does not exist within the SparseSet.
         */
        [[nodiscard]] TKey CopyKeyBasedOnDenseIndex(size_t denseIndex) const
        {
            return _dense.at(denseIndex);
        }

        /**
         * @brief Copies the key out of the sparse set at the given dense index.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method. This method assumes that the dense index is guaranteed to exist. If it does not then the
         * behaviour is undefined. You can guarantee the existence of the dense index by comparing the dense index being
         * used to the length of the SparseSet. See SparseSet::Length for more information.
         *
         * @param denseIndex The location in the dense data to copy from.
         * @return The key at the specified dense location.
         */
        [[nodiscard]] TKey CopyKeyBasedOnDenseIndexUnsafe(size_t denseIndex) const noexcept
        {
            return _dense[denseIndex];
        }

        /**
         * @brief Copies the value out of the sparse set at the given dense index.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @param denseIndex The location in the dense data to copy from.
         * @return The value at the specified dense location.
         *
         * @exception std::out_of_range if the specified dense index does not exist within the SparseSet.
         */
        [[nodiscard]] TValue CopyValueBasedOnDenseIndex(size_t denseIndex) const
        {
            return _dense.at(denseIndex);
        }

        /**
         * @brief Copies the value out of the sparse set at the given dense index.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method. This method assumes that the dense index is guaranteed to exist. IF it does not then the
         * behaviour is undefined. You can guarantee the existence of the dense index by comparing the dense index being
         * used to the length of the SparseSet. See SparseSet::Length for more information.
         *
         * @param denseIndex The location in the dense data to copy from.
         * @return The value at the specified dense location.
         */
        [[nodiscard]] TValue CopyValueBasedOnDenseIndexUnsafe(size_t denseIndex) const noexcept
        {
            return _dense[denseIndex];
        }

        /**
         * @brief Gets the current length of the SparseSet based on the dense data.
         *
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return The length of the SparseSet<TKey, TValue>.
         */
        [[nodiscard]] size_t Length() const noexcept
        {
            return _dense.size();
        }

        /**
         * @brief Fetches the value associated with the provided key.
         *
         * @param key The target key to search for.
         * @return The value as a mutable reference.
         *
         * While this method is not const, it does not modify the SparseSet itself.
         * Calling this without using the result has no effect and introduces overhead for calling a method.
         * This operator shares similar behaviour to that of std::vector. Specifically, if an invalid key is provided,
         * then the resulting behaviour will be undefined.
         */
        [[nodiscard]] TValue& operator[](TKey key) noexcept
        {
            SparsePage* pagePtr = GetPageForKeyIfExists(key);

            return _data[pagePtr->Data[GetIndexInSparsePage(key)] - 1ULL];
        }

        /**
         * @brief Fetches the value associated with the provided key.
         *
         * @param key The target key to search for.
         * @return The value as a mutable reference.
         *
         * While this method is marked as const, it is doing non-const operations, however it does not modify the
         * SparseSet itself. Calling this without using the result has no effect and introduces overhead for calling a
         * method. This operator shares similar behaviour to that of std::vector. Specifically, if an invalid key is
         * provided, then the resulting behaviour will be undefined.
         */
        [[nodiscard]] const TValue& operator[](TKey key) const noexcept
        {
            SparsePage* pagePtr = GetPageForKeyIfExists(key);

            return _data[pagePtr->Data[GetIndexInSparsePage(key)] - 1ULL];
        }

        /**
         * @brief Gets the beginning forward iterator state for this SparseSet.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * While this method is not const, it does not modify the SparseSet itself.
         * Calling this without using the result has no effect and introduces overhead for calling a method.
         *
         * @return SparseSet::ConstIterator starting at the beginning.
         */
        [[nodiscard]] SparseSet<TKey, TValue>::Iterator begin() noexcept
        {
            return SparseSet<TKey, TValue>::Iterator({_dense.begin(), _data.begin()});
        }

        /**
         * @brief Gets the ending forward iterator state for this SparseSet.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * While this method is not const, it does not modify the SparseSet itself.
         * Calling this without using the result has no effect and introduces overhead for calling a method.
         *
         * @return SparseSet::ConstIterator starting at the end.
         */
        [[nodiscard]] SparseSet<TKey, TValue>::Iterator end() noexcept
        {
            return SparseSet<TKey, TValue>::Iterator({_dense.end(), _data.end()});
        }

        /**
         * @brief Gets the beginning forward const iterator state for this SparseSet.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * Calling this without using the result has no effect and introduces overhead for calling a method.
         *
         * @return SparseSet::ConstIterator starting at the beginning.
         */
        [[nodiscard]] SparseSet<TKey, TValue>::ConstIterator begin() const noexcept
        {
            return SparseSet<TKey, TValue>::ConstIterator({_dense.cbegin(), _data.cbegin()});
        }

        /**
         * @brief Gets the ending forward const iterator state for this SparseSet.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * While this method is not const, it does not modify the SparseSet itself.
         * Calling this without using the result has no effect and introduces overhead for calling a method.
         *
         * @return SparseSet::ConstIterator starting at the end.
         */
        [[nodiscard]] SparseSet<TKey, TValue>::ConstIterator end() const noexcept
        {
            return SparseSet<TKey, TValue>::ConstIterator({_dense.cend(), _data.cend()});
        }

        /**
         * @brief Gets the beginning forward const iterator state for this SparseSet.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return SparseSet::ConstIterator starting at the beginning.
         */
        [[nodiscard]] SparseSet<TKey, TValue>::ConstIterator cbegin() const noexcept
        {
            return SparseSet<TKey, TValue>::ConstIterator({_dense.cbegin(), _data.cbegin()});
        }

        /**
         * @brief Gets the ending forward const iterator state for this SparseSet.
         *
         * This function is under special formatting so that range-based for loops are supported.
         * This is a pure method. Calling this without using the result has no effect and introduces overhead for
         * calling a method.
         *
         * @return SparseSet::ConstIterator starting at the end.
         */
        [[nodiscard]] SparseSet<TKey, TValue>::ConstIterator cend() const noexcept
        {
            return SparseSet<TKey, TValue>::ConstIterator({_dense.cend(), _data.cend()});
        }
    };
}
