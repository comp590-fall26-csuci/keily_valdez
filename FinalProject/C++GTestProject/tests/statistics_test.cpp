// Unit tests for toolkit/statistics.hpp.
//
// GoogleTest features used in this file:
//   - Floating-point assertions: EXPECT_DOUBLE_EQ and EXPECT_NEAR
//   - The Pointwise matcher with DoubleNear, to compare two vectors of doubles
//   - ASSERT_* to stop a test whose remaining checks would be meaningless
//   - A value-parameterized test that checks a mathematical property
//
// Floating-point arithmetic rounds, so values computed in different ways rarely match bit for
// bit, and EXPECT_EQ is the wrong tool for them:
//   - EXPECT_DOUBLE_EQ(a, b) passes when a and b are within 4 ULPs (units in the last place) of
//     each other, i.e. equal apart from rounding error. Because ULPs scale with the magnitude of
//     the numbers, it is too strict for results that should be zero.
//   - EXPECT_NEAR(a, b, tolerance) passes when |a - b| <= tolerance. It suits approximate
//     reference values and results that should be (close to) zero.

#include "toolkit/statistics.hpp"

#include <cmath>
#include <stdexcept>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using toolkit::stats::mean;
using toolkit::stats::median;
using toolkit::stats::standard_deviation;
using toolkit::stats::variance;
using toolkit::stats::z_scores;
using ::testing::DoubleNear;
using ::testing::Pointwise;

// A textbook data set: its mean is 5, its variance 4 and its standard deviation exactly 2.
const std::vector<double> kTextbookData = {2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0};

// ------------------------------------------------------------------------------------------------
// mean
// ------------------------------------------------------------------------------------------------

TEST(MeanTest, AveragesTheValues) {
    EXPECT_DOUBLE_EQ(mean({1.0, 2.0, 3.0, 4.0}), 2.5);
    EXPECT_DOUBLE_EQ(mean(kTextbookData), 5.0);
}

TEST(MeanTest, ToleratesRoundingError) {
    // In binary floating point, 0.1 + 0.2 + 0.3 is 0.6000000000000001, so this mean is not
    // exactly 0.2. EXPECT_EQ would fail; EXPECT_DOUBLE_EQ accepts the one-ULP difference.
    EXPECT_DOUBLE_EQ(mean({0.1, 0.2, 0.3}), 0.2);
}

TEST(MeanTest, MeanOfOneValueIsThatValue) {
    EXPECT_DOUBLE_EQ(mean({-7.5}), -7.5);
}

TEST(MeanTest, RejectsEmptyInput) {
    EXPECT_THROW((void)mean({}), std::invalid_argument);
}

// ------------------------------------------------------------------------------------------------
// median
// ------------------------------------------------------------------------------------------------

TEST(MedianTest, PicksTheMiddleValueOfAnOddCount) {
    EXPECT_DOUBLE_EQ(median({5.0, 1.0, 3.0}), 3.0);
}

TEST(MedianTest, AveragesTheTwoMiddleValuesOfAnEvenCount) {
    EXPECT_DOUBLE_EQ(median({4.0, 1.0, 3.0, 2.0}), 2.5);
}

TEST(MedianTest, IsNotPulledAwayByAnOutlier) {
    // A single extreme value drags the mean far away but barely moves the median.
    const std::vector<double> values = {1.0, 2.0, 3.0, 4.0, 1000.0};
    EXPECT_DOUBLE_EQ(median(values), 3.0);
    EXPECT_DOUBLE_EQ(mean(values), 202.0);
}

TEST(MedianTest, RejectsEmptyInput) {
    EXPECT_THROW((void)median({}), std::invalid_argument);
}

// ------------------------------------------------------------------------------------------------
// variance and standard_deviation
// ------------------------------------------------------------------------------------------------

TEST(StandardDeviationTest, MatchesTheTextbookExample) {
    EXPECT_DOUBLE_EQ(variance(kTextbookData), 4.0);
    EXPECT_DOUBLE_EQ(standard_deviation(kTextbookData), 2.0);
}

TEST(StandardDeviationTest, ConstantDataHasNoSpread) {
    EXPECT_DOUBLE_EQ(standard_deviation({3.0, 3.0, 3.0}), 0.0);
}

TEST(StandardDeviationTest, MatchesAnIrrationalResultWithinTolerance) {
    // The exact result is sqrt(1.25) = 1.1180339887..., which has no exact decimal (or binary)
    // representation, so it is compared with a rounded reference value and an explicit tolerance.
    EXPECT_NEAR(standard_deviation({1.0, 2.0, 3.0, 4.0}), 1.118034, 1e-6);
}

TEST(StandardDeviationTest, RejectsEmptyInput) {
    EXPECT_THROW((void)variance({}), std::invalid_argument);
    EXPECT_THROW((void)standard_deviation({}), std::invalid_argument);
}

TEST(VarianceTest, IsUnchangedWhenEveryValueIsShifted) {
    const std::vector<double> values = {0.1, 0.7, 1.3, 2.9};
    std::vector<double> shifted;
    for (const double value : values) {
        shifted.push_back(value + 1000.0);
    }
    // Numbers near 1000 have fewer bits left for their fractional part, so the two variances
    // differ by a tiny rounding error and are compared with a tolerance.
    EXPECT_NEAR(variance(shifted), variance(values), 1e-9);
}

// Multiplying every value by a factor k multiplies the standard deviation by |k|. The test runs
// once for each factor listed in INSTANTIATE_TEST_SUITE_P below.
class StandardDeviationScalingTest : public ::testing::TestWithParam<double> {};

TEST_P(StandardDeviationScalingTest, ScalesWithTheAbsoluteValueOfTheFactor) {
    const std::vector<double> values = {2.0, 3.0, 5.0, 7.0, 11.0};
    const double original = standard_deviation(values);
    // ASSERT_* ends the test immediately when it fails. If the spread were zero, the check below
    // would pass for any factor and prove nothing, so there is no point in continuing.
    ASSERT_GT(original, 0.0);

    const double factor = GetParam();
    std::vector<double> scaled;
    for (const double value : values) {
        scaled.push_back(value * factor);
    }
    EXPECT_NEAR(standard_deviation(scaled), std::abs(factor) * original, 1e-9);
}

INSTANTIATE_TEST_SUITE_P(Factors, StandardDeviationScalingTest,
                         ::testing::Values(-3.0, -1.0, 0.5, 2.0, 1000.0));

// ------------------------------------------------------------------------------------------------
// z_scores
// ------------------------------------------------------------------------------------------------

TEST(ZScoresTest, MeasuresDistanceFromTheMeanInStandardDeviations) {
    // Mean 5 and standard deviation 2: the value 2 is 1.5 standard deviations below the mean.
    // Pointwise(DoubleNear(tolerance), expected) compares the vectors element by element.
    EXPECT_THAT(z_scores(kTextbookData),
                Pointwise(DoubleNear(1e-12), {-1.5, -0.5, -0.5, -0.5, 0.0, 0.0, 1.0, 2.0}));
}

TEST(ZScoresTest, ResultHasMeanZeroAndStandardDeviationOne) {
    const std::vector<double> scores = z_scores({1.0, 2.0, 3.0, 4.0, 10.0});
    // The mean should be 0, but rounding leaves a tiny residue such as 1e-17. EXPECT_DOUBLE_EQ
    // would reject that (it is many ULPs away from 0.0), so EXPECT_NEAR is used.
    EXPECT_NEAR(mean(scores), 0.0, 1e-12);
    EXPECT_NEAR(standard_deviation(scores), 1.0, 1e-12);
}

TEST(ZScoresTest, RejectsDataWithoutSpread) {
    EXPECT_THROW((void)z_scores({4.0, 4.0, 4.0}), std::domain_error);
    EXPECT_THROW((void)z_scores({}), std::invalid_argument);
}

}  // namespace
