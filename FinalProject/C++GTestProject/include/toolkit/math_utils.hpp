// Integer number theory: factorials, Fibonacci numbers, prime numbers and the Collatz sequence.
#pragma once

#include <cstdint>
#include <vector>

namespace toolkit::math {

/// Returns n! = 1 * 2 * ... * n, with factorial(0) == 1.
/// @throws std::invalid_argument if n is negative.
/// @throws std::overflow_error if n > 20, because 21! does not fit in a 64-bit integer.
[[nodiscard]] std::int64_t factorial(int n);

/// Returns the n-th Fibonacci number: fibonacci(0) == 0, fibonacci(1) == 1, and every later
/// number is the sum of the two before it.
/// @throws std::invalid_argument if n is negative.
/// @throws std::overflow_error if n > 92, because fibonacci(93) does not fit in a 64-bit integer.
[[nodiscard]] std::int64_t fibonacci(int n);

/// Returns true if n is a prime number. Numbers below 2, including every negative number, are not
/// prime. Uses trial division, which takes O(sqrt(n)) time.
[[nodiscard]] bool is_prime(std::int64_t n);

/// Returns every prime number <= limit in ascending order, or an empty vector if limit < 2.
/// Uses the sieve of Eratosthenes, which needs one bit of memory for each number up to `limit`.
[[nodiscard]] std::vector<int> primes_up_to(int limit);

/// Returns the prime factorization of n in ascending order, with each prime repeated as many times
/// as it divides n: prime_factors(360) == {2, 2, 2, 3, 3, 5}. Returns an empty vector if n < 2.
[[nodiscard]] std::vector<std::int64_t> prime_factors(std::int64_t n);

/// Returns the number of steps the Collatz sequence needs to get from n down to 1. Each step
/// replaces n with n / 2 if n is even, or with 3n + 1 if n is odd. collatz_steps(1) == 0.
/// @throws std::invalid_argument if n < 1.
/// @throws std::overflow_error if a value in the sequence would not fit in a 64-bit integer.
[[nodiscard]] int collatz_steps(std::int64_t n);

}  // namespace toolkit::math
