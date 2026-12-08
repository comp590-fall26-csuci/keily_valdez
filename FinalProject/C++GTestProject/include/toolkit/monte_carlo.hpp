// Monte Carlo estimation of pi, with an interchangeable source of random numbers.
#pragma once

#include <cstddef>
#include <cstdint>
#include <random>

namespace toolkit::math {

/// A source of random numbers uniformly distributed in [0, 1).
///
/// Code that needs randomness receives a RandomSource& instead of creating its own generator.
/// Production code passes a MersenneTwisterSource; tests can pass a mock that returns chosen
/// values, which turns random behaviour into predictable, testable behaviour.
class RandomSource {
public:
    virtual ~RandomSource() = default;

    /// Returns the next random number in [0, 1).
    virtual double next_unit() = 0;
};

/// A RandomSource backed by the standard 64-bit Mersenne Twister engine.
class MersenneTwisterSource final : public RandomSource {
public:
    /// Two sources created with the same seed produce the same sequence of numbers (when built
    /// with the same standard library).
    explicit MersenneTwisterSource(std::uint64_t seed) : engine_(seed) {}

    double next_unit() override { return distribution_(engine_); }

private:
    std::mt19937_64 engine_;
    std::uniform_real_distribution<double> distribution_{0.0, 1.0};
};

/// Estimates pi by picking `samples` random points (x, y) in the unit square and counting those
/// inside the quarter circle x^2 + y^2 <= 1. The quarter circle covers pi/4 of the square, so
/// 4 * inside / samples approaches pi; the error shrinks roughly like 1 / sqrt(samples).
/// Each sample takes two numbers from `random`: first x, then y.
/// @throws std::invalid_argument if samples is 0.
[[nodiscard]] double estimate_pi(RandomSource& random, std::size_t samples);

}  // namespace toolkit::math
