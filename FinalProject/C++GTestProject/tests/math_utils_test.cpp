// Unit tests for toolkit/math_utils.hpp.
//
// GoogleTest features used in this file:
//   - TEST with EXPECT_EQ, EXPECT_TRUE and EXPECT_FALSE
//   - EXPECT_THROW, EXPECT_NO_THROW and the ThrowsMessage matcher
//   - Value-parameterized tests (TEST_P) with Values(), ValuesIn() and custom test names
//   - PrintTo() to print a test parameter readably
//   - EXPECT_PRED1 for predicates with informative failure messages
//   - Container matchers: ElementsAre, IsEmpty, SizeIs, Contains, Not, Each, ContainerEq
//   - Custom matchers defined with MATCHER and MATCHER_P
//   - SCOPED_TRACE, SetUpTestSuite() and GTEST_SKIP()

#include "toolkit/math_utils.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <numeric>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using toolkit::math::collatz_steps;
using toolkit::math::factorial;
using toolkit::math::fibonacci;
using toolkit::math::is_prime;
using toolkit::math::prime_factors;
using toolkit::math::primes_up_to;
using ::testing::Contains;
using ::testing::ContainerEq;
using ::testing::Each;
using ::testing::ElementsAre;
using ::testing::HasSubstr;
using ::testing::IsEmpty;
using ::testing::Not;
using ::testing::SizeIs;
using ::testing::ThrowsMessage;

// Custom matchers. MATCHER(name, description) defines a matcher called name(); inside its body,
// `arg` is the value being tested. The description is used in failure messages, and `negation`
// is true when the matcher is used inside Not().
MATCHER(IsPrime, negation ? "is not prime" : "is prime") {
    return is_prime(arg);
}

// MATCHER_P adds a parameter (`expected` here). Anything streamed into *result_listener is
// appended to the failure message, to explain why the match failed.
MATCHER_P(MultipliesTo, expected,
          std::string(negation ? "doesn't multiply" : "multiplies") + " to " +
              ::testing::PrintToString(expected)) {
    const std::int64_t product =
        std::accumulate(arg.begin(), arg.end(), std::int64_t{1}, std::multiplies<>());
    *result_listener << "whose product is " << product;
    return product == expected;
}

// ------------------------------------------------------------------------------------------------
// factorial
// ------------------------------------------------------------------------------------------------

TEST(FactorialTest, ZeroFactorialIsOne) {
    EXPECT_EQ(factorial(0), 1);
}

TEST(FactorialTest, ComputesSmallFactorials) {
    EXPECT_EQ(factorial(1), 1);
    EXPECT_EQ(factorial(5), 120);
    EXPECT_EQ(factorial(10), 3'628'800);
}

TEST(FactorialTest, ComputesLargestFactorialThatFitsIn64Bits) {
    EXPECT_EQ(factorial(20), 2'432'902'008'176'640'000);
}

// factorial() is [[nodiscard]], so inside EXPECT_THROW its unused result is discarded explicitly
// with (void); otherwise the compiler warns about the ignored return value.
TEST(FactorialTest, RejectsNegativeInput) {
    EXPECT_THROW((void)factorial(-1), std::invalid_argument);
}

TEST(FactorialTest, RejectsInputWhoseResultWouldOverflow) {
    EXPECT_NO_THROW((void)factorial(20));
    EXPECT_THROW((void)factorial(21), std::overflow_error);
}

// ThrowsMessage<E>(m) checks both the exception type and its what() message. It takes a
// callable, here a lambda, rather than a statement.
TEST(FactorialTest, ErrorMessageExplainsTheProblem) {
    EXPECT_THAT([] { return factorial(-5); },
                ThrowsMessage<std::invalid_argument>(HasSubstr("must not be negative")));
}

// ------------------------------------------------------------------------------------------------
// fibonacci: a value-parameterized test driven by a table of known values
// ------------------------------------------------------------------------------------------------

struct FibonacciCase {
    int n;
    std::int64_t expected;
};

// GoogleTest calls PrintTo() to show a test parameter, for example in failure messages. Without
// it, a FibonacciCase would be printed as a dump of its raw bytes.
void PrintTo(const FibonacciCase& test_case, std::ostream* out) {
    *out << "fibonacci(" << test_case.n << ") == " << test_case.expected;
}

// A fixture derived from TestWithParam<T>; GetParam() returns the current T.
class FibonacciValueTest : public ::testing::TestWithParam<FibonacciCase> {};

TEST_P(FibonacciValueTest, MatchesKnownValue) {
    const FibonacciCase& test_case = GetParam();
    EXPECT_EQ(fibonacci(test_case.n), test_case.expected);
}

// Runs MatchesKnownValue once per FibonacciCase. The optional last argument names each generated
// test, e.g. KnownValues/FibonacciValueTest.MatchesKnownValue/N50 instead of .../4.
// (The lambda parameter is not called `info`: the macro already uses that name internally, and
// reusing it triggers -Wshadow.)
INSTANTIATE_TEST_SUITE_P(
    KnownValues, FibonacciValueTest,
    ::testing::Values(FibonacciCase{0, 0}, FibonacciCase{1, 1}, FibonacciCase{2, 1},
                      FibonacciCase{10, 55}, FibonacciCase{50, 12'586'269'025},
                      FibonacciCase{92, 7'540'113'804'746'346'429}),
    [](const ::testing::TestParamInfo<FibonacciCase>& param_info) {
        return "N" + std::to_string(param_info.param.n);
    });

// A test suite cannot mix TEST and TEST_P, so the error cases live in a suite of their own.
TEST(FibonacciTest, RejectsInputOutsideTheSupportedRange) {
    EXPECT_THROW((void)fibonacci(-1), std::invalid_argument);
    EXPECT_THROW((void)fibonacci(93), std::overflow_error);
}

// ------------------------------------------------------------------------------------------------
// is_prime
// ------------------------------------------------------------------------------------------------

TEST(IsPrimeTest, NumbersBelowTwoAreNotPrime) {
    EXPECT_FALSE(is_prime(-7));
    EXPECT_FALSE(is_prime(0));
    EXPECT_FALSE(is_prime(1));
}

constexpr std::array<std::int64_t, 8> kKnownPrimes = {
    2, 3, 5, 97, 7'919, 1'000'003, 2'147'483'647, 1'000'000'000'039,
};

// Squares of primes check the loop bound in is_prime(): stopping one divisor too early would
// report them as prime. 561 is the smallest Carmichael number, a composite that fools some
// probabilistic primality tests.
constexpr std::array<std::int64_t, 8> kKnownComposites = {
    4, 25, 49, 91, 561, 1'000'001, 2'147'483'649, 1'000'006'000'009,
};

class KnownPrimeTest : public ::testing::TestWithParam<std::int64_t> {};

TEST_P(KnownPrimeTest, IsPrime) {
    // On failure, EXPECT_PRED1 shows the argument's value ("where GetParam() evaluates to 91"),
    // which EXPECT_TRUE(is_prime(GetParam())) would not.
    EXPECT_PRED1(is_prime, GetParam());
}

// ValuesIn() takes the parameters from a container instead of listing them inline.
INSTANTIATE_TEST_SUITE_P(MathUtils, KnownPrimeTest, ::testing::ValuesIn(kKnownPrimes));

class KnownCompositeTest : public ::testing::TestWithParam<std::int64_t> {};

TEST_P(KnownCompositeTest, IsNotPrime) {
    EXPECT_THAT(GetParam(), Not(IsPrime()));
}

INSTANTIATE_TEST_SUITE_P(MathUtils, KnownCompositeTest, ::testing::ValuesIn(kKnownComposites));

// ------------------------------------------------------------------------------------------------
// primes_up_to: container matchers
// ------------------------------------------------------------------------------------------------

TEST(PrimesUpToTest, ListsPrimesInAscendingOrder) {
    EXPECT_THAT(primes_up_to(30), ElementsAre(2, 3, 5, 7, 11, 13, 17, 19, 23, 29));
}

TEST(PrimesUpToTest, IncludesTheLimitWhenItIsPrime) {
    EXPECT_THAT(primes_up_to(13), ElementsAre(2, 3, 5, 7, 11, 13));
}

TEST(PrimesUpToTest, ReturnsNothingBelowTwo) {
    EXPECT_THAT(primes_up_to(1), IsEmpty());
    EXPECT_THAT(primes_up_to(-10), IsEmpty());
}

TEST(PrimesUpToTest, FindsTheTwentyFivePrimesBelowOneHundred) {
    const std::vector<int> primes = primes_up_to(100);
    EXPECT_THAT(primes, SizeIs(25));
    EXPECT_THAT(primes, Contains(97));
    EXPECT_THAT(primes, Not(Contains(91)));  // 91 = 7 * 13
    EXPECT_THAT(primes, Each(IsPrime()));
}

// ------------------------------------------------------------------------------------------------
// prime_factors
// ------------------------------------------------------------------------------------------------

TEST(PrimeFactorsTest, RepeatsFactorsThatDivideMoreThanOnce) {
    EXPECT_THAT(prime_factors(360), ElementsAre(2, 2, 2, 3, 3, 5));
}

TEST(PrimeFactorsTest, PrimeIsItsOwnOnlyFactor) {
    EXPECT_THAT(prime_factors(97), ElementsAre(97));
}

TEST(PrimeFactorsTest, FindsALargePrimeFactor) {
    EXPECT_THAT(prime_factors(2 * 1'000'000'007LL), ElementsAre(2, 1'000'000'007));
}

TEST(PrimeFactorsTest, NumbersBelowTwoHaveNoFactors) {
    EXPECT_THAT(prime_factors(1), IsEmpty());
    EXPECT_THAT(prime_factors(0), IsEmpty());
    EXPECT_THAT(prime_factors(-12), IsEmpty());
}

TEST(PrimeFactorsTest, FactorizesEveryNumberUpToOneThousand) {
    for (std::int64_t n = 2; n <= 1000; ++n) {
        // SCOPED_TRACE adds "n = ..." to every failure reported while it is in scope, so a
        // failure inside the loop says which input caused it.
        SCOPED_TRACE("n = " + std::to_string(n));
        const std::vector<std::int64_t> factors = prime_factors(n);
        EXPECT_THAT(factors, Each(IsPrime()));
        EXPECT_THAT(factors, MultipliesTo(n));
        EXPECT_TRUE(std::is_sorted(factors.begin(), factors.end()));
    }
}

// ------------------------------------------------------------------------------------------------
// collatz_steps
// ------------------------------------------------------------------------------------------------

TEST(CollatzStepsTest, OneNeedsNoSteps) {
    EXPECT_EQ(collatz_steps(1), 0);
}

TEST(CollatzStepsTest, CountsTheStepsOfKnownSequences) {
    EXPECT_EQ(collatz_steps(6), 8);          // 6, 3, 10, 5, 16, 8, 4, 2, 1
    EXPECT_EQ(collatz_steps(27), 111);       // climbs as high as 9232 before falling to 1
    EXPECT_EQ(collatz_steps(837'799), 524);  // the longest sequence below one million
}

TEST(CollatzStepsTest, RejectsNonPositiveInput) {
    EXPECT_THROW((void)collatz_steps(0), std::invalid_argument);
    EXPECT_THROW((void)collatz_steps(-4), std::invalid_argument);
}

TEST(CollatzStepsTest, ReportsOverflowInsteadOfWrappingAround) {
    // The largest 64-bit integer is odd, so the very first step, 3n + 1, would overflow.
    EXPECT_THROW((void)collatz_steps(std::numeric_limits<std::int64_t>::max()),
                 std::overflow_error);
}

// ------------------------------------------------------------------------------------------------
// Cross-checking is_prime() against primes_up_to()
//
// The two functions use independent algorithms (trial division and a sieve), so comparing them
// over a whole range catches mistakes that a handful of hand-picked examples could miss.
// ------------------------------------------------------------------------------------------------

// Returns every prime <= limit, found by testing each number with is_prime().
std::vector<int> primes_by_trial_division(int limit) {
    std::vector<int> primes;
    for (int n = 0; n <= limit; ++n) {
        if (is_prime(n)) {
            primes.push_back(n);
        }
    }
    return primes;
}

class PrimeCrossCheckTest : public ::testing::Test {
protected:
    static constexpr int kLimit = 100'000;

    // SetUpTestSuite() runs once, before the first test of this suite (SetUp() would run before
    // every test), so the sieve is built once and shared by all the tests below.
    static void SetUpTestSuite() { sieve_primes_ = primes_up_to(kLimit); }

    static void TearDownTestSuite() { sieve_primes_.clear(); }

    static inline std::vector<int> sieve_primes_;
};

TEST_F(PrimeCrossCheckTest, SieveFindsTheKnownNumberOfPrimes) {
    // There are exactly 9,592 primes below 100,000.
    EXPECT_THAT(sieve_primes_, SizeIs(9'592));
}

TEST_F(PrimeCrossCheckTest, IsPrimeAgreesWithTheSieve) {
    // If the two lists differ, ContainerEq reports exactly which numbers are missing or extra
    // instead of printing two lists of 9,592 numbers.
    EXPECT_THAT(primes_by_trial_division(kLimit), ContainerEq(sieve_primes_));
}

// Slow tests are skipped unless the environment variable TOOLKIT_RUN_SLOW_TESTS is set to 1,
// which `./run_tests.sh --slow` does.
bool slow_tests_enabled() {
    const char* value = std::getenv("TOOLKIT_RUN_SLOW_TESTS");
    return value != nullptr && std::string_view(value) == "1";
}

TEST(PrimeCrossCheckSlowTest, IsPrimeAgreesWithTheSieveUpToTenMillion) {
    if (!slow_tests_enabled()) {
        // GTEST_SKIP() ends the test here; it is reported as skipped, not as passed.
        GTEST_SKIP() << "slow test; set TOOLKIT_RUN_SLOW_TESTS=1 to run it";
    }
    constexpr int kLimit = 10'000'000;
    EXPECT_THAT(primes_by_trial_division(kLimit), ContainerEq(primes_up_to(kLimit)));
}

}  // namespace
