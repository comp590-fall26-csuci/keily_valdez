#include "toolkit/math_utils.hpp"

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>

namespace toolkit::math {

namespace {

// The largest inputs whose results still fit in std::int64_t.
constexpr int kMaxFactorialInput = 20;
constexpr int kMaxFibonacciInput = 92;

// Checks the argument of factorial() and fibonacci(): a negative n is invalid, and an n above
// `max_input` would overflow the 64-bit result.
void validate_input(const char* function, int n, int max_input) {
    if (n < 0) {
        throw std::invalid_argument(std::string(function) + ": n must not be negative, got " +
                                    std::to_string(n));
    }
    if (n > max_input) {
        throw std::overflow_error(std::string(function) + ": the result for n = " +
                                  std::to_string(n) + " does not fit in 64 bits (the maximum n is " +
                                  std::to_string(max_input) + ")");
    }
}

}  // namespace

std::int64_t factorial(int n) {
    validate_input("factorial", n, kMaxFactorialInput);
    std::int64_t result = 1;
    for (int factor = 2; factor <= n; ++factor) {
        result *= factor;
    }
    return result;
}

std::int64_t fibonacci(int n) {
    validate_input("fibonacci", n, kMaxFibonacciInput);
    if (n == 0) {
        return 0;
    }
    // Walk up the sequence remembering only the last two numbers. This takes O(n) time, whereas
    // the textbook recursive definition takes exponential time.
    std::int64_t previous = 0;  // fibonacci(i - 1)
    std::int64_t current = 1;   // fibonacci(i)
    for (int i = 2; i <= n; ++i) {
        const std::int64_t next = previous + current;
        previous = current;
        current = next;
    }
    return current;
}

bool is_prime(std::int64_t n) {
    if (n < 2) {
        return false;
    }
    if (n < 4) {
        return true;  // 2 and 3
    }
    if (n % 2 == 0 || n % 3 == 0) {
        return false;
    }
    // Every prime above 3 is one less or one more than a multiple of 6, so only divisors of the
    // form 6k - 1 and 6k + 1 need checking. The condition `divisor <= n / divisor` means
    // divisor * divisor <= n, written so that the multiplication cannot overflow.
    for (std::int64_t divisor = 5; divisor <= n / divisor; divisor += 6) {
        if (n % divisor == 0 || n % (divisor + 2) == 0) {
            return false;
        }
    }
    return true;
}

std::vector<int> primes_up_to(int limit) {
    if (limit < 2) {
        return {};
    }
    const auto max = static_cast<std::size_t>(limit);

    // is_composite[n] is set to true once n is known to be a multiple of a smaller prime.
    std::vector<bool> is_composite(max + 1, false);

    // Every composite number <= max has a prime factor <= sqrt(max), so it is enough to cross out
    // the multiples of the primes up to sqrt(max).
    for (std::size_t candidate = 2; candidate * candidate <= max; ++candidate) {
        if (is_composite[candidate]) {
            continue;
        }
        // Smaller multiples of `candidate` have a smaller prime factor and are already crossed
        // out, so start at candidate * candidate.
        for (std::size_t multiple = candidate * candidate; multiple <= max; multiple += candidate) {
            is_composite[multiple] = true;
        }
    }

    std::vector<int> primes;
    for (std::size_t n = 2; n <= max; ++n) {
        if (!is_composite[n]) {
            primes.push_back(static_cast<int>(n));
        }
    }
    return primes;
}

std::vector<std::int64_t> prime_factors(std::int64_t n) {
    std::vector<std::int64_t> factors;
    if (n < 2) {
        return factors;
    }
    // Divide out each divisor as often as possible, smallest first. Composite divisors such as 4
    // never divide `remaining`, because their prime factors have already been divided out.
    std::int64_t remaining = n;
    for (std::int64_t divisor = 2; divisor <= remaining / divisor; ++divisor) {
        while (remaining % divisor == 0) {
            factors.push_back(divisor);
            remaining /= divisor;
        }
    }
    // Once no factor up to sqrt(remaining) is left, whatever remains above 1 is itself prime.
    if (remaining > 1) {
        factors.push_back(remaining);
    }
    return factors;
}

int collatz_steps(std::int64_t n) {
    if (n < 1) {
        throw std::invalid_argument("collatz_steps: n must be positive, got " + std::to_string(n));
    }
    // For odd values above this limit, 3 * value + 1 would overflow std::int64_t.
    constexpr std::int64_t kMaxOddValue = (std::numeric_limits<std::int64_t>::max() - 1) / 3;

    int steps = 0;
    std::int64_t value = n;
    while (value != 1) {
        if (value % 2 == 0) {
            value /= 2;
        } else if (value <= kMaxOddValue) {
            value = 3 * value + 1;
        } else {
            throw std::overflow_error("collatz_steps: the sequence starting at " + std::to_string(n) +
                                      " exceeds the 64-bit integer range");
        }
        ++steps;
    }
    return steps;
}

}  // namespace toolkit::math
