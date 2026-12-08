// A fixed-capacity first-in, first-out queue that overwrites its oldest element when full.
#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "toolkit/contracts.hpp"

namespace toolkit {

/// A first-in, first-out (FIFO) queue with a fixed capacity, stored in a single array.
///
/// The elements occupy a window of the array that starts at the oldest element and wraps around
/// from the last slot to the first, so pushing and popping never move the other elements. When
/// the buffer is full, push() overwrites the oldest element, which suits "keep the last N values"
/// tasks such as moving averages or logs of recent events.
///
/// T must be default-constructible (to fill the array) and movable.
template <typename T>
class RingBuffer {
    static_assert(!std::is_same_v<T, bool>,
                  "RingBuffer<bool> is not supported: std::vector<bool> stores packed bits and "
                  "cannot return references to its elements");

public:
    /// Creates an empty buffer that can hold `capacity` elements.
    /// @throws std::invalid_argument if capacity is 0.
    explicit RingBuffer(std::size_t capacity) : slots_(validated_capacity(capacity)) {}

    /// Appends `value` as the newest element. If the buffer is full, the oldest element is
    /// overwritten.
    void push(T value) {
        // slot_index(size_) is the first free slot or, when the buffer is full, the oldest element.
        slots_[slot_index(size_)] = std::move(value);
        if (full()) {
            head_ = slot_index(1);  // the oldest element was just overwritten
        } else {
            ++size_;
        }
    }

    /// Removes and returns the oldest element.
    /// Precondition: the buffer is not empty.
    T pop() {
        TOOLKIT_EXPECTS(!empty());
        T value = std::move(slots_[head_]);
        head_ = slot_index(1);
        --size_;
        return value;
    }

    /// Removes and returns the oldest element, or returns std::nullopt if the buffer is empty.
    [[nodiscard]] std::optional<T> try_pop() {
        if (empty()) {
            return std::nullopt;
        }
        return pop();
    }

    /// Returns the oldest element. Precondition: the buffer is not empty.
    [[nodiscard]] const T& front() const {
        TOOLKIT_EXPECTS(!empty());
        return slots_[head_];
    }

    /// Returns the newest element. Precondition: the buffer is not empty.
    [[nodiscard]] const T& back() const {
        TOOLKIT_EXPECTS(!empty());
        return slots_[slot_index(size_ - 1)];
    }

    /// Removes every element. The capacity does not change.
    void clear() {
        for (T& slot : slots_) {
            slot = T{};  // release what old elements hold, such as a string's memory
        }
        head_ = 0;
        size_ = 0;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::size_t capacity() const noexcept { return slots_.size(); }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] bool full() const noexcept { return size_ == capacity(); }

private:
    /// Returns the array index of the element `offset` positions after the oldest one.
    [[nodiscard]] std::size_t slot_index(std::size_t offset) const noexcept {
        return (head_ + offset) % slots_.size();
    }

    static std::size_t validated_capacity(std::size_t capacity) {
        if (capacity == 0) {
            throw std::invalid_argument("RingBuffer: capacity must be at least 1");
        }
        return capacity;
    }

    std::vector<T> slots_;  // fixed-size storage; its size is the capacity
    std::size_t head_ = 0;  // index of the oldest element
    std::size_t size_ = 0;  // number of elements currently stored
};

}  // namespace toolkit
