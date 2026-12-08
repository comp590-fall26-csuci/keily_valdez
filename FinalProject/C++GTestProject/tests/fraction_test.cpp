// Unit tests for toolkit/fraction.hpp.
//
// GoogleTest features used in this file:
//   - A test fixture (TEST_F) that gives every test the same ready-made objects
//   - Comparison assertions (EXPECT_LT, EXPECT_GE, ...) on a user-defined type
//   - How GoogleTest prints a user-defined type (operator<< and PrintToString)
//   - A helper returning ::testing::AssertionResult, for failure messages that explain themselves
//   - The WhenSorted and ThrowsMessage matchers

#include "toolkit/fraction.hpp"

#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using toolkit::math::Fraction;
using ::testing::ElementsAre;
using ::testing::HasSubstr;
using ::testing::ThrowsMessage;
using ::testing::WhenSorted;

// Checks the Fraction invariant: lowest terms and a positive denominator. Returning an
// AssertionResult instead of a bool lets the failure message say what is wrong, e.g.
// "Value of: IsNormalized(...)  Actual: false (2/4 can still be reduced by 2)".
::testing::AssertionResult IsNormalized(const Fraction& value) {
    if (value.denominator() <= 0) {
        return ::testing::AssertionFailure() << value << " has a denominator that is not positive";
    }
    if (const std::int64_t divisor = std::gcd(value.numerator(), value.denominator());
        divisor != 1) {
        return ::testing::AssertionFailure() << value << " can still be reduced by " << divisor;
    }
    return ::testing::AssertionSuccess();
}

// ------------------------------------------------------------------------------------------------
// Construction
// ------------------------------------------------------------------------------------------------

TEST(FractionConstructionTest, ReducesToLowestTerms) {
    const Fraction fraction(6, 8);
    EXPECT_EQ(fraction.numerator(), 3);
    EXPECT_EQ(fraction.denominator(), 4);
}

TEST(FractionConstructionTest, KeepsTheSignInTheNumerator) {
    EXPECT_EQ(Fraction(1, -2), Fraction(-1, 2));
    EXPECT_EQ(Fraction(-1, -2), Fraction(1, 2));
    EXPECT_EQ(Fraction(1, -2).denominator(), 2);
}

TEST(FractionConstructionTest, DefaultsToZero) {
    EXPECT_EQ(Fraction(), Fraction(0, 1));
}

TEST(FractionConstructionTest, ZeroHasASingleRepresentation) {
    EXPECT_EQ(Fraction(0, -5), Fraction());
    EXPECT_EQ(Fraction(0, 7).denominator(), 1);
}

TEST(FractionConstructionTest, EveryConstructedFractionIsNormalized) {
    for (std::int64_t numerator = -12; numerator <= 12; ++numerator) {
        for (std::int64_t denominator = -12; denominator <= 12; ++denominator) {
            if (denominator == 0) {
                continue;
            }
            EXPECT_TRUE(IsNormalized(Fraction(numerator, denominator)))
                << "constructed as Fraction(" << numerator << ", " << denominator << ")";
        }
    }
}

TEST(FractionConstructionTest, RejectsAZeroDenominator) {
    EXPECT_THROW(Fraction(1, 0), std::invalid_argument);
}

// ------------------------------------------------------------------------------------------------
// Arithmetic, comparison and printing, using a fixture
// ------------------------------------------------------------------------------------------------

// A fixture holds objects that several tests use. GoogleTest creates a new FractionTest object
// for every TEST_F, so changes one test makes to the members are never seen by another test.
// Members initialized here need no SetUp() function.
class FractionTest : public ::testing::Test {
protected:
    const Fraction half_{1, 2};
    const Fraction third_{1, 3};
    const Fraction two_thirds_{2, 3};
};

TEST_F(FractionTest, Adds) {
    EXPECT_EQ(half_ + third_, Fraction(5, 6));
}

TEST_F(FractionTest, Subtracts) {
    EXPECT_EQ(half_ - third_, Fraction(1, 6));
    EXPECT_EQ(third_ - half_, Fraction(-1, 6));
}

TEST_F(FractionTest, Multiplies) {
    EXPECT_EQ(half_ * two_thirds_, third_);
}

TEST_F(FractionTest, Divides) {
    EXPECT_EQ(third_ / half_, two_thirds_);
}

TEST_F(FractionTest, Negates) {
    EXPECT_EQ(-half_, Fraction(-1, 2));
    EXPECT_EQ(-(-half_), half_);
}

TEST_F(FractionTest, MixesWithIntegers) {
    // Integers convert to Fractions implicitly, on either side of an operator.
    EXPECT_EQ(half_ + 1, Fraction(3, 2));
    EXPECT_EQ(2 * third_, two_thirds_);
}

TEST_F(FractionTest, CompoundAssignmentUpdatesTheFraction) {
    Fraction total;
    total += half_;
    total += third_;
    total *= 6;
    EXPECT_EQ(total, 5);  // (1/2 + 1/3) * 6
}

TEST_F(FractionTest, DivisionByZeroThrows) {
    EXPECT_THAT([this] { return half_ / Fraction(0); },
                ThrowsMessage<std::domain_error>(HasSubstr("division by zero")));
}

TEST_F(FractionTest, ComparesByValue) {
    EXPECT_LT(third_, half_);
    EXPECT_GT(two_thirds_, half_);
    EXPECT_LE(half_, Fraction(2, 4));  // equal values also satisfy <=
    EXPECT_GE(half_, Fraction(-3, 4));
    EXPECT_NE(half_, third_);
}

TEST_F(FractionTest, OrdersNegativeValuesCorrectly) {
    EXPECT_LT(Fraction(-1, 2), Fraction(-1, 3));
    EXPECT_LT(-two_thirds_, -half_);
}

TEST_F(FractionTest, SortsByValue) {
    const std::vector<Fraction> values = {two_thirds_, -half_, third_, Fraction(0)};
    // WhenSorted sorts a copy of the container with operator< and then applies the inner matcher.
    EXPECT_THAT(values, WhenSorted(ElementsAre(-half_, Fraction(0), third_, two_thirds_)));
}

TEST_F(FractionTest, ConvertsToString) {
    EXPECT_EQ(half_.to_string(), "1/2");
    EXPECT_EQ(Fraction(-6, 3).to_string(), "-2");  // whole numbers are written without "/1"
}

TEST_F(FractionTest, ConvertsToDouble) {
    EXPECT_DOUBLE_EQ(half_.to_double(), 0.5);
    EXPECT_DOUBLE_EQ(third_.to_double(), 1.0 / 3.0);
}

TEST_F(FractionTest, GoogleTestPrintsFractionsReadably) {
    // PrintToString() formats a value the way GoogleTest does in failure messages. Because
    // Fraction has an operator<<, a failed EXPECT_EQ shows "1/2" rather than a dump of raw bytes.
    EXPECT_EQ(::testing::PrintToString(half_), "1/2");
}

}  // namespace
