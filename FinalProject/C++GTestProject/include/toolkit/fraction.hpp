// An exact rational number, such as 3/4, that is always kept in lowest terms.
#pragma once

#include <cstdint>
#include <ostream>
#include <string>

namespace toolkit::math {

/// An exact rational number: numerator / denominator.
///
/// A Fraction is always stored in lowest terms with a positive denominator, so Fraction(2, -4) is
/// stored as -1/2. Because every value has exactly one representation, two fractions are equal
/// exactly when their numerators and denominators are equal.
///
/// Arithmetic is exact but not checked for overflow: intermediate products must fit in 64 bits.
class Fraction {
public:
    /// Creates the fraction numerator/denominator, reduced to lowest terms. The constructor is
    /// deliberately not `explicit`, so that integers convert to fractions automatically and
    /// expressions such as `Fraction(1, 2) + 1` work.
    /// @throws std::invalid_argument if denominator is 0.
    Fraction(std::int64_t numerator = 0, std::int64_t denominator = 1);

    [[nodiscard]] std::int64_t numerator() const noexcept { return numerator_; }
    [[nodiscard]] std::int64_t denominator() const noexcept { return denominator_; }

    /// Returns the value as a double, which may be rounded (1/3 has no exact binary representation).
    [[nodiscard]] double to_double() const noexcept;

    /// Returns "numerator/denominator", or just "numerator" when the denominator is 1.
    [[nodiscard]] std::string to_string() const;

    Fraction& operator+=(const Fraction& other);
    Fraction& operator-=(const Fraction& other);
    Fraction& operator*=(const Fraction& other);
    /// @throws std::domain_error if `other` is zero.
    Fraction& operator/=(const Fraction& other);

    // The remaining operators are "hidden friends": because they are defined inside the class,
    // they are only found when at least one operand is a Fraction. That keeps them out of overload
    // resolution for unrelated types, while still allowing mixed expressions like 1 + Fraction(1, 2).

    friend Fraction operator+(Fraction lhs, const Fraction& rhs) {
        lhs += rhs;
        return lhs;
    }
    friend Fraction operator-(Fraction lhs, const Fraction& rhs) {
        lhs -= rhs;
        return lhs;
    }
    friend Fraction operator*(Fraction lhs, const Fraction& rhs) {
        lhs *= rhs;
        return lhs;
    }
    friend Fraction operator/(Fraction lhs, const Fraction& rhs) {
        lhs /= rhs;
        return lhs;
    }
    friend Fraction operator-(const Fraction& value) {
        return Fraction(-value.numerator_, value.denominator_);
    }

    friend bool operator==(const Fraction& lhs, const Fraction& rhs) noexcept {
        return lhs.numerator_ == rhs.numerator_ && lhs.denominator_ == rhs.denominator_;
    }
    friend bool operator!=(const Fraction& lhs, const Fraction& rhs) noexcept {
        return !(lhs == rhs);
    }
    friend bool operator<(const Fraction& lhs, const Fraction& rhs) noexcept {
        // a/b < c/d is equivalent to a*d < c*b, because both denominators are positive.
        return lhs.numerator_ * rhs.denominator_ < rhs.numerator_ * lhs.denominator_;
    }
    friend bool operator>(const Fraction& lhs, const Fraction& rhs) noexcept { return rhs < lhs; }
    friend bool operator<=(const Fraction& lhs, const Fraction& rhs) noexcept { return !(rhs < lhs); }
    friend bool operator>=(const Fraction& lhs, const Fraction& rhs) noexcept { return !(lhs < rhs); }

    /// Writes to_string() to `out`. GoogleTest also uses this operator to print Fraction values in
    /// assertion failure messages.
    friend std::ostream& operator<<(std::ostream& out, const Fraction& value) {
        return out << value.to_string();
    }

private:
    /// Moves the sign into the numerator and divides out the common factors.
    void normalize() noexcept;

    std::int64_t numerator_;
    std::int64_t denominator_;
};

}  // namespace toolkit::math
