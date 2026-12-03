#include "containers/backpressurequeue.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <memory>
#include <thread>
#include <vector>

using NonBlockingQueue_t = ExtraClasses::BackpressureQueue<int, 3, false>;

TEST(Components_ExtraClasses, BackpressureQueueFifoOrder) {
    NonBlockingQueue_t queue;

    ASSERT_FALSE(queue.hasNext());
    ASSERT_TRUE(queue.pushFront(1));
    ASSERT_TRUE(queue.pushFront(2));
    ASSERT_TRUE(queue.pushFront(3));
    ASSERT_TRUE(queue.hasNext());

    ASSERT_EQ(1, queue.takeFront());
    ASSERT_EQ(2, queue.takeFront());
    ASSERT_EQ(3, queue.takeFront());
    ASSERT_FALSE(queue.hasNext());
}

TEST(Components_ExtraClasses, BackpressureQueueRejectsWhenFull) {
    NonBlockingQueue_t queue;

    ASSERT_TRUE(queue.pushFront(1));
    ASSERT_TRUE(queue.pushFront(2));
    ASSERT_TRUE(queue.pushFront(3));
    ASSERT_FALSE(queue.pushFront(4));

    ASSERT_EQ(1, queue.takeFront());
    ASSERT_TRUE(queue.pushFront(4));

    ASSERT_EQ(2, queue.takeFront());
    ASSERT_EQ(3, queue.takeFront());
    ASSERT_EQ(4, queue.takeFront());
    ASSERT_FALSE(queue.hasNext());
}

TEST(Components_ExtraClasses, BackpressureQueueCanPushReflectsCapacity) {
    NonBlockingQueue_t queue;

    ASSERT_TRUE(queue.canPush());
    ASSERT_TRUE(queue.pushFront(1));
    ASSERT_TRUE(queue.canPush());
    ASSERT_TRUE(queue.pushFront(2));
    ASSERT_TRUE(queue.pushFront(3));
    ASSERT_FALSE(queue.canPush());

    ASSERT_EQ(1, queue.takeFront());
    ASSERT_TRUE(queue.canPush());
}

TEST(Components_ExtraClasses, BackpressureQueueSupportsMoveOnlyValues) {
    ExtraClasses::BackpressureQueue<std::unique_ptr<int>, 2, false> queue;

    ASSERT_TRUE(queue.pushFront(std::make_unique<int>(42)));
    auto value = queue.takeFront();

    ASSERT_NE(nullptr, value);
    ASSERT_EQ(42, *value);
    ASSERT_FALSE(queue.hasNext());
}

TEST(Components_ExtraClasses, BackpressureQueueProducerConsumer) {
    constexpr int total = 10000;
    ExtraClasses::BackpressureQueue<int, 16, false> queue;

    std::atomic<bool> producerFinished {false};
    std::vector<int> received;
    received.reserve(total);

    std::thread producer([&queue, &producerFinished]() {
        for (int i = 0; i < total; ++i) {
            while (!queue.pushFront(int(i))) {
                std::this_thread::yield();
            }
        }
        producerFinished.store(true);
    });

    std::thread consumer([&queue, &producerFinished, &received]() {
        while (received.size() < std::size_t(total)) {
            if (queue.hasNext()) {
                received.push_back(queue.takeFront());
            } else if (producerFinished.load()) {
                break;
            } else {
                std::this_thread::yield();
            }
        }
    });

    producer.join();
    consumer.join();

    ASSERT_EQ(std::size_t(total), received.size());
    for (int i = 0; i < total; ++i) {
        ASSERT_EQ(i, received[std::size_t(i)]);
    }
}
