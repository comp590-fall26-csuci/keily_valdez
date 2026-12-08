// Unit tests for toolkit/ring_buffer.hpp.
//
// GoogleTest features used in this file:
//   - Typed tests (TYPED_TEST): one set of tests that runs for several element types
//   - A name generator that gives each typed instance a readable name
//   - The Optional matcher for std::optional results
//   - Death tests (EXPECT_DEATH) for precondition violations that terminate the program

#include "toolkit/ring_buffer.hpp"

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using toolkit::RingBuffer;
using ::testing::Optional;

// Creates a test value of type T from a number, so that one test body can fill a RingBuffer<int>,
// a RingBuffer<double> or a RingBuffer<std::string>. Different numbers give different values.
// RingBuffer stores and returns values unchanged, so the tests can compare doubles with EXPECT_EQ.
template <typename T>
T make_value(int number) {
    if constexpr (std::is_same_v<T, std::string>) {
        return "item-" + std::to_string(number);
    } else {
        return static_cast<T>(number);
    }
}

// ------------------------------------------------------------------------------------------------
// Typed tests
// ------------------------------------------------------------------------------------------------

// The fixture of a typed test is a class template; T is the element type being tested.
template <typename T>
class RingBufferTest : public ::testing::Test {
protected:
    static constexpr std::size_t kCapacity = 3;

    // Pushes `count` values made from the numbers first, first + 1, ...
    void push_values(int first, int count) {
        for (int number = first; number < first + count; ++number) {
            buffer_.push(make_value<T>(number));
        }
    }

    RingBuffer<T> buffer_{kCapacity};
};

// Every TYPED_TEST below runs once for each of these types.
using ElementTypes = ::testing::Types<int, double, std::string>;

// Names the typed instances RingBufferTest/int, RingBufferTest/double and RingBufferTest/string
// instead of RingBufferTest/0, /1 and /2.
class ElementTypeNames {
public:
    template <typename T>
    static std::string GetName(int /*index*/) {
        if constexpr (std::is_same_v<T, int>) {
            return "int";
        } else if constexpr (std::is_same_v<T, double>) {
            return "double";
        } else {
            static_assert(std::is_same_v<T, std::string>, "add a name for the new element type");
            return "string";
        }
    }
};

TYPED_TEST_SUITE(RingBufferTest, ElementTypes, ElementTypeNames);

// Inside a TYPED_TEST, TypeParam is the current element type and TestFixture the fixture class.
// Fixture members must be accessed through `this->`, because the test class inherits them from a
// base class that depends on the template parameter.

TYPED_TEST(RingBufferTest, StartsEmpty) {
    EXPECT_TRUE(this->buffer_.empty());
    EXPECT_FALSE(this->buffer_.full());
    EXPECT_EQ(this->buffer_.size(), 0u);
    EXPECT_EQ(this->buffer_.capacity(), TestFixture::kCapacity);
}

TYPED_TEST(RingBufferTest, PopsValuesInTheOrderTheyWerePushed) {
    this->push_values(1, 3);
    EXPECT_EQ(this->buffer_.pop(), make_value<TypeParam>(1));
    EXPECT_EQ(this->buffer_.pop(), make_value<TypeParam>(2));
    EXPECT_EQ(this->buffer_.pop(), make_value<TypeParam>(3));
    EXPECT_TRUE(this->buffer_.empty());
}

TYPED_TEST(RingBufferTest, FrontIsTheOldestAndBackTheNewestValue) {
    this->push_values(1, 2);
    EXPECT_EQ(this->buffer_.front(), make_value<TypeParam>(1));
    EXPECT_EQ(this->buffer_.back(), make_value<TypeParam>(2));
    EXPECT_EQ(this->buffer_.size(), 2u);
}

TYPED_TEST(RingBufferTest, OverwritesTheOldestValueWhenFull) {
    this->push_values(1, 4);  // one more than the capacity, so value 1 is overwritten
    EXPECT_TRUE(this->buffer_.full());
    EXPECT_EQ(this->buffer_.size(), TestFixture::kCapacity);
    EXPECT_EQ(this->buffer_.front(), make_value<TypeParam>(2));
    EXPECT_EQ(this->buffer_.back(), make_value<TypeParam>(4));
}

TYPED_TEST(RingBufferTest, WrapsAroundTheEndOfItsStorage) {
    this->push_values(0, 2);
    // Each push followed by a pop moves the oldest element one slot further, so ten rounds take
    // it around the three-slot storage several times.
    for (int number = 2; number < 12; ++number) {
        this->buffer_.push(make_value<TypeParam>(number));
        ASSERT_EQ(this->buffer_.pop(), make_value<TypeParam>(number - 2))
            << "after pushing value " << number;
    }
}

TYPED_TEST(RingBufferTest, TryPopReturnsNulloptWhenEmpty) {
    EXPECT_EQ(this->buffer_.try_pop(), std::nullopt);
}

TYPED_TEST(RingBufferTest, TryPopReturnsTheOldestValue) {
    this->push_values(7, 2);
    // Optional(m) matches a std::optional that holds a value matching m.
    EXPECT_THAT(this->buffer_.try_pop(), Optional(make_value<TypeParam>(7)));
    EXPECT_EQ(this->buffer_.size(), 1u);
}

TYPED_TEST(RingBufferTest, ClearRemovesEveryValueButKeepsTheCapacity) {
    this->push_values(1, 3);
    this->buffer_.clear();
    EXPECT_TRUE(this->buffer_.empty());
    EXPECT_EQ(this->buffer_.capacity(), TestFixture::kCapacity);

    this->buffer_.push(make_value<TypeParam>(9));
    EXPECT_EQ(this->buffer_.front(), make_value<TypeParam>(9));
}

// ------------------------------------------------------------------------------------------------
// Construction
// ------------------------------------------------------------------------------------------------

TEST(RingBufferConstructionTest, RejectsZeroCapacity) {
    EXPECT_THROW(RingBuffer<int>(0), std::invalid_argument);
}

// ------------------------------------------------------------------------------------------------
// Death tests
//
// pop(), front() and back() require a non-empty buffer, and breaking that precondition terminates
// the program (see toolkit/contracts.hpp). EXPECT_DEATH runs the statement in a child process and
// passes if that process dies with a message on stderr that matches the regular expression.
//
// GoogleTest runs test suites whose names end in "DeathTest" before all other tests, as
// recommended for death tests, so they are named accordingly.
// ------------------------------------------------------------------------------------------------

TEST(RingBufferDeathTest, PopOnAnEmptyBufferTerminates) {
    RingBuffer<int> buffer(2);
    // The parentheses are escaped because they are special characters in a regular expression.
    EXPECT_DEATH(buffer.pop(), "Precondition failed: !empty\\(\\)");
}

TEST(RingBufferDeathTest, FrontAndBackOnAnEmptyBufferTerminate) {
    const RingBuffer<int> buffer(2);
    EXPECT_DEATH((void)buffer.front(), "Precondition failed");
    EXPECT_DEATH((void)buffer.back(), "Precondition failed");
}

TEST(RingBufferDeathTest, PopAfterTheLastValueWasRemovedTerminates) {
    RingBuffer<int> buffer(2);
    buffer.push(1);
    EXPECT_EQ(buffer.pop(), 1);
    EXPECT_DEATH(buffer.pop(), "Precondition failed");
}

}  // namespace
