// Unit tests for toolkit/monte_carlo.hpp.
//
// GoogleTest features used in this file:
//   - GoogleMock: MOCK_METHOD, EXPECT_CALL with WillOnce, WillRepeatedly and Times, ON_CALL,
//     NiceMock and StrictMock
//   - A fixture with a SetUp() function
//   - EXPECT_NEAR for a result that is random by nature
//   - A DISABLED_ test

#include "toolkit/monte_carlo.hpp"

#include <chrono>
#include <stdexcept>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using toolkit::math::estimate_pi;
using toolkit::math::MersenneTwisterSource;
using toolkit::math::RandomSource;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

constexpr double kPi = 3.14159265358979323846;

// A mock implementation of RandomSource. MOCK_METHOD generates next_unit(); each test decides
// what it returns (with EXPECT_CALL or ON_CALL), and GoogleMock checks how often it was called.
class MockRandomSource : public RandomSource {
public:
    MOCK_METHOD(double, next_unit, (), (override));
};

// ------------------------------------------------------------------------------------------------
// EXPECT_CALL: set return values and verify the calls
// ------------------------------------------------------------------------------------------------

TEST(EstimatePiTest, CountsThePointsInsideTheQuarterCircle) {
    MockRandomSource random;
    // estimate_pi() reads the coordinates as (x, y) pairs. The WillOnce actions are used in order,
    // and because there are six of them, exactly six calls are expected.
    EXPECT_CALL(random, next_unit())
        .WillOnce(Return(0.1))
        .WillOnce(Return(0.2))  // (0.1, 0.2) is inside
        .WillOnce(Return(0.5))
        .WillOnce(Return(0.5))  // (0.5, 0.5) is inside
        .WillOnce(Return(0.9))
        .WillOnce(Return(0.8));  // (0.9, 0.8) is outside: 0.81 + 0.64 > 1

    // Two of the three points are inside, so the estimate is 4 * 2/3.
    EXPECT_DOUBLE_EQ(estimate_pi(random, 3), 4.0 * 2.0 / 3.0);
}

TEST(EstimatePiTest, DrawsTwoNumbersPerSample) {
    MockRandomSource random;
    // Times(n) requires exactly n calls; WillRepeatedly supplies the result of each of them.
    EXPECT_CALL(random, next_unit()).Times(2 * 50).WillRepeatedly(Return(0.5));
    EXPECT_DOUBLE_EQ(estimate_pi(random, 50), 4.0);  // every point (0.5, 0.5) is inside
}

TEST(EstimatePiTest, RejectsZeroSamplesBeforeDrawingAnyNumber) {
    // A StrictMock fails the test on any call that no EXPECT_CALL allows. With no EXPECT_CALL at
    // all, this also verifies that estimate_pi() checks its argument before using `random`.
    StrictMock<MockRandomSource> random;
    EXPECT_THROW((void)estimate_pi(random, 0), std::invalid_argument);
}

// ------------------------------------------------------------------------------------------------
// ON_CALL: set return values without verifying the calls
// ------------------------------------------------------------------------------------------------

// These tests only care about the result of estimate_pi(), not about how it calls the mock, so the
// fixture sets a default return value with ON_CALL instead of expecting calls with EXPECT_CALL.
// A NiceMock accepts calls that have no EXPECT_CALL without printing a warning for each one.
class EstimatePiStubTest : public ::testing::Test {
protected:
    // SetUp() runs before each test in this fixture, after the constructor.
    void SetUp() override { ON_CALL(random_, next_unit()).WillByDefault(Return(0.0)); }

    NiceMock<MockRandomSource> random_;
};

TEST_F(EstimatePiStubTest, PointsInsideTheCircleGiveFour) {
    // Every point is (0, 0), the default set in SetUp().
    EXPECT_DOUBLE_EQ(estimate_pi(random_, 10), 4.0);
}

TEST_F(EstimatePiStubTest, PointsOutsideTheCircleGiveZero) {
    // A newer ON_CALL takes precedence over the one in SetUp(). (0.99, 0.99) is outside.
    ON_CALL(random_, next_unit()).WillByDefault(Return(0.99));
    EXPECT_DOUBLE_EQ(estimate_pi(random_, 10), 0.0);
}

// ------------------------------------------------------------------------------------------------
// The real random number generator
// ------------------------------------------------------------------------------------------------

TEST(EstimatePiTest, ApproachesPiWithRealRandomNumbers) {
    MersenneTwisterSource random(/*seed=*/2026);
    // With one million samples the standard error of the estimate is about 0.0016. A tolerance of
    // 0.01 leaves a wide safety margin and still catches a broken implementation.
    EXPECT_NEAR(estimate_pi(random, 1'000'000), kPi, 0.01);
}

TEST(EstimatePiTest, SameSeedGivesTheSameEstimate) {
    MersenneTwisterSource first(/*seed=*/42);
    MersenneTwisterSource second(/*seed=*/42);
    // Both runs perform exactly the same calculation, so the results must be identical, and exact
    // comparison with EXPECT_EQ is correct here even for doubles.
    EXPECT_EQ(estimate_pi(first, 10'000), estimate_pi(second, 10'000));
}

// The DISABLED_ prefix keeps a test compiled but skips it by default; GoogleTest reports the number
// of disabled tests at the end of every run so they are not forgotten. Timing checks like this one
// are unreliable on busy machines. Run it with:
//   ./run_tests.sh -- --gtest_also_run_disabled_tests
TEST(EstimatePiTest, DISABLED_OneMillionSamplesTakeLessThanOneSecond) {
    MersenneTwisterSource random(/*seed=*/1);
    const auto start = std::chrono::steady_clock::now();
    (void)estimate_pi(random, 1'000'000);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    EXPECT_LT(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count(), 1000);
}

}  // namespace
