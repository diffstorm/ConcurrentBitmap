#ifndef BITMAP_H
#define BITMAP_H

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <vector>

class Bitmap {
public:
    Bitmap(int width, int height)
        : width(validateDimension(width)),
          height(validateDimension(height)),
          bitmap(byteCountFor(this->width, this->height), 0) {}

    Bitmap(const Bitmap&) = delete;
    Bitmap& operator=(const Bitmap&) = delete;

    void resize(int newWidth, int newHeight) {
        int validatedWidth = validateDimension(newWidth);
        int validatedHeight = validateDimension(newHeight);
        std::unique_lock<std::shared_mutex> lock(mtx);
        width = validatedWidth;
        height = validatedHeight;
        bitmap.assign(byteCountFor(width, height), 0);
    }

    int getWidth() const {
        std::shared_lock<std::shared_mutex> lock(mtx);
        return width;
    }

    int getHeight() const {
        std::shared_lock<std::shared_mutex> lock(mtx);
        return height;
    }

    void setBit(int x, int y) {
        std::unique_lock<std::shared_mutex> lock(mtx);
        setBitInternal(x, y);
    }

    void clearBit(int x, int y) {
        std::unique_lock<std::shared_mutex> lock(mtx);
        clearBitInternal(x, y);
    }

    bool getBit(int x, int y) const {
        std::shared_lock<std::shared_mutex> lock(mtx);
        return getBitInternal(x, y);
    }

    void clear() {
        std::unique_lock<std::shared_mutex> lock(mtx);
        std::fill(bitmap.begin(), bitmap.end(), static_cast<uint8_t>(0));
    }

    std::vector<uint8_t> get() const {
        std::shared_lock<std::shared_mutex> lock(mtx);
        return bitmap;
    }

    void print(std::ostream& os = std::cout) const {
        std::shared_lock<std::shared_mutex> lock(mtx);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                os << (getBitInternal(x, y) ? '*' : ' ');
            }
            os << '\n';
        }
    }

private:
    static int validateDimension(int dim) {
        if (dim < 0) {
            throw std::invalid_argument("Bitmap dimensions must be non-negative");
        }
        return dim;
    }

    static std::size_t byteCountFor(int w, int h) {
        std::size_t bits = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
        return (bits + 7) / 8;
    }

    bool isValidCoordinate(int x, int y) const {
        return x >= 0 && x < width && y >= 0 && y < height;
    }

    std::size_t bitIndex(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
               static_cast<std::size_t>(x);
    }

    void setBitInternal(int x, int y) {
        if (isValidCoordinate(x, y)) {
            std::size_t index = bitIndex(x, y);
            bitmap[index / 8] |= static_cast<uint8_t>(1u << (index % 8));
        }
    }

    void clearBitInternal(int x, int y) {
        if (isValidCoordinate(x, y)) {
            std::size_t index = bitIndex(x, y);
            bitmap[index / 8] &= static_cast<uint8_t>(~(1u << (index % 8)));
        }
    }

    bool getBitInternal(int x, int y) const {
        if (isValidCoordinate(x, y)) {
            std::size_t index = bitIndex(x, y);
            return (bitmap[index / 8] & static_cast<uint8_t>(1u << (index % 8))) != 0;
        }
        return false;
    }

    int width;
    int height;
    std::vector<uint8_t> bitmap;
    mutable std::shared_mutex mtx;
};

#endif // BITMAP_H
