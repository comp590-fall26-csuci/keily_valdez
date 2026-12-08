#include "toolkit/fraction.hpp"

#include <numeric>
#include <stdexcept>

namespace toolkit::math {

Fraction::Fraction(std::int64_t numerator, std::int64_t denominator)
    : numerator_(numerator), denominator_(denominator) {
    if (denominator_ == 0) {
        throw std::invalid_argument("Fraction: the denominator must not be zero");
    }
    normalize();
}

double Fraction::to_double() const noexcept {
    return static_cast<double>(numerator_) / static_cast<double>(denominator_);
}

std::string Fraction::to_string() const {
    if (denominator_ == 1) {
        return std::to_string(numerator_);
    }
    return std::to_string(numerator_) + "/" + std::to_string(denominator_);
}

Fraction& Fraction::operator+=(const Fraction& other) {
    // a/b + c/d = (a*d + c*b) / (b*d). The constructor reduces the result to lowest terms.
    *this = Fraction(numerator_ * other.denominator_ + other.numerator_ * denominator_,
                     denominator_ * other.denominator_);
    return *this;
}

Fraction& Fraction::operator-=(const Fraction& other) {
    return *this += -other;
}

Fraction& Fraction::operator*=(const Fraction& other) {
    *this = Fraction(numerator_ * other.numerator_, denominator_ * other.denominator_);
    return *this;
}

Fraction& Fraction::operator/=(const Fraction& other) {
    if (other.numerator_ == 0) {
        throw std::domain_error("Fraction: division by zero");
    }
    // Dividing by c/d means multiplying by d/c. If c is negative, the constructor moves the sign
    // from the new denominator back to the numerator.
    *this = Fraction(numerator_ * other.denominator_, denominator_ * other.numerator_);
    return *this;
}

void Fraction::normalize() noexcept {
    // Keep the sign in the numerator so that the denominator is always positive.
    if (denominator_ < 0) {
        numerator_ = -numerator_;
        denominator_ = -denominator_;
    }
    // Divide out the greatest common divisor. Because gcd(0, d) == d, every representation of
    // zero becomes 0/1.
    const std::int64_t divisor = std::gcd(numerator_, denominator_);
    numerator_ /= divisor;
    denominator_ /= divisor;
}

}  // namespace toolkit::math
