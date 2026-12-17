// CMake resolves these system headers; Cppcheck uses its library models.
// cppcheck-suppress-begin missingIncludeSystem
#include <cstddef>
#include <cstdint>
#include <thread>

#include <gtest/gtest.h>
// cppcheck-suppress-end missingIncludeSystem
#include "../include/uart_ring_buffer.hpp"

using namespace embedded;

// GoogleTest registers the test bodies at runtime.
// cppcheck-suppress unusedFunction
TEST(RingBufferTest, InitialState) {
    RingBuffer<int, 8> rb;
    EXPECT_TRUE(rb.empty());
    EXPECT_FALSE(rb.full());
    EXPECT_EQ(rb.size(), 0u);
    EXPECT_EQ(rb.capacity(), 8u);
}

TEST(RingBufferTest, BasicPushPop) {
    RingBuffer<int, 8> rb;
    EXPECT_TRUE(rb.push(1));
    EXPECT_TRUE(rb.push(2));
    EXPECT_TRUE(rb.push(3));

    int out = 0;
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 1);
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 2);
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 3);
    EXPECT_FALSE(rb.pop(out));
    EXPECT_EQ(out, 3);
}

TEST(RingBufferTest, Peek) {
    RingBuffer<int, 8> rb;
    int out = -1;
    EXPECT_FALSE(rb.peek(out));
    EXPECT_EQ(out, -1);

    ASSERT_TRUE(rb.push(42));
    ASSERT_TRUE(rb.peek(out));
    EXPECT_EQ(out, 42);
    out = -1;
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 42);
    EXPECT_FALSE(rb.peek(out));
    EXPECT_EQ(out, 42);
}

TEST(RingBufferTest, FullBuffer) {
    RingBuffer<int, 8> rb;
    EXPECT_TRUE(rb.push(1));
    EXPECT_TRUE(rb.push(2));
    EXPECT_TRUE(rb.push(3));
    EXPECT_TRUE(rb.push(4));
    EXPECT_TRUE(rb.push(5));
    EXPECT_TRUE(rb.push(6));
    EXPECT_TRUE(rb.push(7));
    EXPECT_TRUE(rb.push(8));
    EXPECT_FALSE(rb.push(9));
    EXPECT_TRUE(rb.full());
    for (int expected = 1; expected <= 8; ++expected) {
        int out = 0;
        ASSERT_TRUE(rb.pop(out));
        EXPECT_EQ(out, expected);
    }
}

TEST(RingBufferTest, WrapAround) {
    RingBuffer<int, 4> rb;

    EXPECT_TRUE(rb.push(1));
    EXPECT_TRUE(rb.push(2));
    EXPECT_TRUE(rb.push(3));
    EXPECT_TRUE(rb.push(4));
    EXPECT_FALSE(rb.push(5));

    int out = 0;
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 1);
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 2);

    EXPECT_TRUE(rb.push(5));
    EXPECT_TRUE(rb.push(6));
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 3);
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 4);
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 5);
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 6);
    EXPECT_FALSE(rb.pop(out));
}

TEST(RingBufferTest, EmptyAndFullCycles) {
    RingBuffer<int, 4> rb;

    for (int cycle = 0; cycle < 20; ++cycle) {
        const int base = cycle * 4;
        for (int i = 0; i < 4; ++i) {
            ASSERT_TRUE(rb.push(base + i));
        }
        EXPECT_TRUE(rb.full());
        EXPECT_FALSE(rb.push(-1));
        for (int i = 0; i < 4; ++i) {
            int out = -1;
            ASSERT_TRUE(rb.pop(out));
            EXPECT_EQ(out, base + i);
        }
        EXPECT_TRUE(rb.empty());
    }
}

TEST(RingBufferTest, ClearAllowsReuse) {
    RingBuffer<int, 4> rb;
    ASSERT_TRUE(rb.push(10));
    ASSERT_TRUE(rb.push(20));
    rb.clear();
    EXPECT_EQ(rb.size(), 0u);
    EXPECT_TRUE(rb.empty());
    int out = 0;
    EXPECT_FALSE(rb.pop(out));
    ASSERT_TRUE(rb.push(30));
    ASSERT_TRUE(rb.pop(out));
    EXPECT_EQ(out, 30);
}

TEST(RingBufferTest, ConcurrentSpsc) {
    constexpr std::size_t count = 100000;
    const auto expected_byte = [](std::size_t i) noexcept {
        return static_cast<std::uint8_t>(i ^ (i >> 8U));
    };
    RingBuffer<std::uint8_t, 64> rb;
    std::size_t mismatches = 0;

    std::thread producer([&] {
        for (std::size_t i = 0; i < count; ++i) {
            while (!rb.push(expected_byte(i))) {
                std::this_thread::yield();
            }
        }
    });
    std::thread consumer([&] {
        for (std::size_t i = 0; i < count; ++i) {
            std::uint8_t out = 0;
            while (!rb.pop(out)) {
                std::this_thread::yield();
            }
            if (out != expected_byte(i)) {
                ++mismatches;
            }
        }
    });
    producer.join();
    consumer.join();

    EXPECT_EQ(mismatches, 0u);
    EXPECT_TRUE(rb.empty());
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
