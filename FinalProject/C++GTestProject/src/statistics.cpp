#include "toolkit/statistics.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>

namespace toolkit::stats {

namespace {

// None of the statistics in this file is defined for an empty sample.
void require_values(const std::vector<double>& values, const char* function) {
    if (values.empty()) {
        throw std::invalid_argument(std::string(function) + ": requires at least one value");
    }
}

}  // namespace

double mean(const std::vector<double>& values) {
    require_values(values, "mean");
    const double sum = std::accumulate(values.begin(), values.end(), 0.0);
    return sum / static_cast<double>(values.size());
}

double median(std::vector<double> values) {
    require_values(values, "median");
    // std::nth_element moves the value that belongs in the middle into place and puts smaller or
    // equal values before it. That takes O(n) time, while fully sorting would take O(n log n).
    const auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
    std::nth_element(values.begin(), middle, values.end());
    if (values.size() % 2 == 1) {
        return *middle;
    }
    // For an even count, the median is the mean of the two middle values. The lower of the two is
    // the largest value in the first half.
    const double lower_middle = *std::max_element(values.begin(), middle);
    return (lower_middle + *middle) / 2.0;
}

double variance(const std::vector<double>& values) {
    require_values(values, "variance");
    const double average = mean(values);
    double sum_of_squares = 0.0;
    for (const double value : values) {
        const double deviation = value - average;
        sum_of_squares += deviation * deviation;
    }
    return sum_of_squares / static_cast<double>(values.size());
}

double standard_deviation(const std::vector<double>& values) {
    require_values(values, "standard_deviation");
    return std::sqrt(variance(values));
}

std::vector<double> z_scores(const std::vector<double>& values) {
    require_values(values, "z_scores");
    const double average = mean(values);
    const double spread = standard_deviation(values);
    if (spread == 0.0) {
        throw std::domain_error("z_scores: all values are equal, so the standard deviation is 0");
    }
    std::vector<double> scores;
    scores.reserve(values.size());
    for (const double value : values) {
        scores.push_back((value - average) / spread);
    }
    return scores;
}

}  // namespace toolkit::stats
