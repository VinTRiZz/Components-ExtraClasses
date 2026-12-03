#include <gtest/gtest.h>

#include <Components/ExtraClasses/Cache/LRU.h>

#include <Components/Logger/Logger.h>

using namespace ExtraClasses;

TEST(Components_ExtraClasses, CacheLRURegularWork) {
    constexpr auto ITEMCOUNT {10};
    constexpr auto ITEMCOUNT_FCYCLE {11}; // In cycles, value 0 is invalid hash in map

    LRUCache<int, std::string, ITEMCOUNT> cache;
    ASSERT_EQ(ITEMCOUNT, cache.capacity());

    for (int i = 1; i < ITEMCOUNT_FCYCLE; ++i) {
        cache.put(i, std::to_string(i));
    }
    ASSERT_EQ(ITEMCOUNT, cache.size()) << "Some items not inserted";

    for (int i = 1; i < ITEMCOUNT_FCYCLE; ++i) {
        ASSERT_TRUE(cache.contains(i)) << "Value not inserted: " << i;
    }

    for (int i = 1; i < ITEMCOUNT_FCYCLE; ++i) {
        auto&& existingVal = cache.get(i);
        ASSERT_TRUE(existingVal.has_value()) << "Value not inserted: " << i;
        EXPECT_EQ(std::to_string(i), existingVal.value()) << "Invalid value in cache";
    }

    for (int i = 1; i < ITEMCOUNT_FCYCLE; ++i) {
        ASSERT_TRUE(cache.erase(i)) << "Value not erased: " << i;
    }

    cache.clear();
    ASSERT_TRUE(cache.empty());
    ASSERT_EQ(0, cache.size());
    ASSERT_EQ(ITEMCOUNT, cache.capacity()); // Check that size still same
    for (int i = 1; i < ITEMCOUNT_FCYCLE; ++i) {
        ASSERT_FALSE(cache.contains(i)) << "Value exist: " << i;
    }
}

TEST(Components_ExtraClasses, CacheLRUOverflowCheck) {
    constexpr auto ITEMCOUNT {10};
    constexpr auto ITEMCOUNT_FCYCLE {11}; // In cycles, value 0 is invalid hash in map

    LRUCache<int, std::string, ITEMCOUNT> cache;
    ASSERT_EQ(ITEMCOUNT, cache.capacity());

    // Overflow cache
    for (int i = 1; i < ITEMCOUNT_FCYCLE * 2 - 1; ++i) { // -1 because of (ITEMCOUNT + 1) * 2 = ITEMCOUNT * 2 + 2
        cache.put(i, std::to_string(i));
        COMPLOG_SYNC_DEBUG("INSERTED", i);
    }
    ASSERT_EQ(ITEMCOUNT, cache.size()) << "Cache overflow";

    // Check what even inserted
    for (int i = 1; i < ITEMCOUNT_FCYCLE; ++i) {
        const auto actualKey = i + ITEMCOUNT;
        ASSERT_TRUE(cache.contains(actualKey)) << "Value after overflow not inserted: " << actualKey;

        auto&& existingVal = cache.get(actualKey);
        ASSERT_TRUE(existingVal.has_value());
        EXPECT_EQ(std::to_string(actualKey), existingVal.value()) << "Invalid value in cache after overflow";
    }

    // Check for double-free or same errors
    cache.clear();
    ASSERT_TRUE(cache.empty());
    ASSERT_EQ(0, cache.size());
    ASSERT_EQ(ITEMCOUNT, cache.capacity()); // Check that size still same
}
