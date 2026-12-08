#include "toolkit/monte_carlo.hpp"

#include <stdexcept>

namespace toolkit::math {

double estimate_pi(RandomSource& random, std::size_t samples) {
    if (samples == 0) {
        throw std::invalid_argument("estimate_pi: samples must be greater than zero");
    }
    std::size_t inside = 0;
    for (std::size_t i = 0; i < samples; ++i) {
        const double x = random.next_unit();
        const double y = random.next_unit();
        if (x * x + y * y <= 1.0) {
            ++inside;
        }
    }
    // inside / samples approximates the area of the quarter circle, which is pi / 4.
    return 4.0 * static_cast<double>(inside) / static_cast<double>(samples);
}

}  // namespace toolkit::math
