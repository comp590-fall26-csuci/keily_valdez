// Descriptive statistics for a sample of floating-point values.
//
// variance() and standard_deviation() compute *population* statistics: they divide by the number
// of values N, not by N - 1 as the sample (Bessel-corrected) versions do.
#pragma once

#include <vector>

namespace toolkit::stats {

/// Returns the arithmetic mean (the average) of `values`.
/// @throws std::invalid_argument if `values` is empty.
[[nodiscard]] double mean(const std::vector<double>& values);

/// Returns the middle value of `values` in sorted order, or the mean of the two middle values when
/// the count is even. Takes `values` by value because it reorders its own copy.
/// @throws std::invalid_argument if `values` is empty.
[[nodiscard]] double median(std::vector<double> values);

/// Returns the population variance: the average squared distance of the values from their mean.
/// @throws std::invalid_argument if `values` is empty.
[[nodiscard]] double variance(const std::vector<double>& values);

/// Returns the population standard deviation, which is the square root of variance().
/// @throws std::invalid_argument if `values` is empty.
[[nodiscard]] double standard_deviation(const std::vector<double>& values);

/// Returns the z-score of every value: how many standard deviations it lies above (positive) or
/// below (negative) the mean. The result always has a mean of 0 and a standard deviation of 1.
/// @throws std::invalid_argument if `values` is empty.
/// @throws std::domain_error if all values are equal, because the standard deviation is then 0.
[[nodiscard]] std::vector<double> z_scores(const std::vector<double>& values);

}  // namespace toolkit::stats
