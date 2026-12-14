#include <gtest/gtest.h>
#include <atomic>
#include <thread>
#include "bitmap.h"

// Test constructor
TEST(BitmapTest, Constructor) {
    Bitmap bmp(10, 5);
    EXPECT_EQ(bmp.getWidth(), 10);
    EXPECT_EQ(bmp.getHeight(), 5);
    // Check if all bits are initialized to 0
    for (int y = 0; y < 5; ++y) {
        for (int x = 0; x < 10; ++x) {
            EXPECT_FALSE(bmp.getBit(x, y));
        }
    }
}

// Test setting and getting bits
TEST(BitmapTest, SetAndGetBit) {
    Bitmap bmp(10, 5);
    bmp.setBit(3, 2);
    EXPECT_TRUE(bmp.getBit(3, 2));
    bmp.clearBit(3, 2);
    EXPECT_FALSE(bmp.getBit(3, 2));
}

// Test resizing
TEST(BitmapTest, Resize) {
    Bitmap bmp(10, 5);
    bmp.setBit(3, 2);
    bmp.resize(20, 10);
    EXPECT_EQ(bmp.getWidth(), 20);
    EXPECT_EQ(bmp.getHeight(), 10);
    // Check that the bit was cleared after resizing
    EXPECT_FALSE(bmp.getBit(3, 2));
}

// Test clearing the bitmap
TEST(BitmapTest, Clear) {
    Bitmap bmp(10, 5);
    bmp.setBit(3, 2);
    bmp.clear();
    for (int y = 0; y < 5; ++y) {
        for (int x = 0; x < 10; ++x) {
            EXPECT_FALSE(bmp.getBit(x, y));
        }
    }
}

// Test getting the bitmap data
TEST(BitmapTest, GetBitmap) {
    Bitmap bmp(10, 5);
    bmp.setBit(3, 2);
    const auto& data = bmp.get();
    // Verify the internal representation
    size_t index = 2 * 10 + 3;
    EXPECT_EQ(data[index / 8], 1 << (index % 8));
}

// Test invalid coordinates
TEST(BitmapTest, InvalidCoordinates) {
    Bitmap bmp(10, 5);
    EXPECT_NO_THROW(bmp.setBit(10, 5));
    EXPECT_NO_THROW(bmp.clearBit(10, 5));
    EXPECT_FALSE(bmp.getBit(10, 5));
    EXPECT_FALSE(bmp.getBit(-1, -1));
}

// Test print function (output should be visually checked)
TEST(BitmapTest, Print) {
    Bitmap bmp(5, 5);
    bmp.setBit(0, 0);
    bmp.setBit(4, 4);
    bmp.print();
}

// Regression test: resize clears ALL previously set bits (even at bit index 0)
TEST(BitmapTest, ResizeClearsAllBits) {
    Bitmap bmp(10, 5);
    bmp.setBit(0, 0);
    bmp.setBit(3, 2);
    bmp.resize(20, 10);
    for (int y = 0; y < 10; ++y) {
        for (int x = 0; x < 20; ++x) {
            EXPECT_FALSE(bmp.getBit(x, y)) << "Bit (" << x << "," << y << ") was not cleared after resize";
        }
    }
}

// Regression test: negative dimensions throw std::invalid_argument
TEST(BitmapTest, NegativeDimensionsRejected) {
    EXPECT_THROW(Bitmap(-1, 5), std::invalid_argument);
    EXPECT_THROW(Bitmap(5, -1), std::invalid_argument);
    Bitmap bmp(4, 4);
    EXPECT_THROW(bmp.resize(-2, 4), std::invalid_argument);
    EXPECT_EQ(bmp.getWidth(), 4);
    EXPECT_EQ(bmp.getHeight(), 4);
}

// Concurrency test: concurrent setBit/clearBit/getBit/getWidth/getHeight/get/resize
TEST(BitmapTest, ConcurrentAccessAndResize) {
    Bitmap bmp(32, 32);
    std::atomic<bool> running{true};
    std::vector<std::thread> threads;

    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([&, t]() {
            int i = 0;
            while (running) {
                int w = bmp.getWidth();
                int h = bmp.getHeight();
                if (w > 0 && h > 0) {
                    int x = (i + t) % w;
                    int y = (i / 4 + t) % h;
                    bmp.setBit(x, y);
                    (void)bmp.getBit(x, y);
                    bmp.clearBit(x, y);
                }
                if (i % 50 == 0) {
                    auto snapshot = bmp.get();
                    (void)snapshot.size();
                }
                ++i;
            }
        });
    }

    threads.emplace_back([&]() {
        int i = 0;
        while (running) {
            bmp.resize((i % 2 == 0) ? 16 : 32, (i % 2 == 0) ? 16 : 32);
            ++i;
        }
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    running = false;
    for (auto& th : threads) {
        th.join();
    }
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
