#include "toolkit/string_utils.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <stdexcept>

namespace toolkit::text {

namespace {

constexpr std::string_view kWhitespace = " \t\n\v\f\r";
constexpr int kAlphabetSize = 26;

// The <cctype> functions take an int that must be representable as unsigned char. A plain char
// is signed on most platforms, and passing a negative value (for example a byte of a UTF-8
// character) is undefined behavior, so each character is converted to unsigned char first.
char to_upper_char(char c) {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
}

char to_lower_char(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

bool is_letter_or_digit(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0;
}

// Moves `letter` forward by `offset` (0 to 25) places in the alphabet that begins with `first`
// ('a' or 'A'), wrapping around from the last letter to the first.
char rotate_letter(char letter, char first, int offset) {
    return static_cast<char>(first + (letter - first + offset) % kAlphabetSize);
}

// One "digit" of a Roman numeral. The subtractive pairs (CM = 900, IV = 4, ...) are listed as
// digits of their own, which lets both conversions below work greedily from the largest digit.
struct RomanDigit {
    int value;
    std::string_view symbol;
};

// Sorted from the largest value to the smallest, which the greedy loops rely on.
constexpr std::array<RomanDigit, 13> kRomanDigits = {{
    {1000, "M"},
    {900, "CM"},
    {500, "D"},
    {400, "CD"},
    {100, "C"},
    {90, "XC"},
    {50, "L"},
    {40, "XL"},
    {10, "X"},
    {9, "IX"},
    {5, "V"},
    {4, "IV"},
    {1, "I"},
}};

constexpr int kMinRoman = 1;
constexpr int kMaxRoman = 3999;

}  // namespace

std::string to_upper(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), to_upper_char);
    return result;
}

std::string to_lower(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), to_lower_char);
    return result;
}

std::string trim(std::string_view text) {
    const std::size_t first = text.find_first_not_of(kWhitespace);
    if (first == std::string_view::npos) {
        return {};  // the text is empty or contains only whitespace
    }
    const std::size_t last = text.find_last_not_of(kWhitespace);
    return std::string(text.substr(first, last - first + 1));
}

std::vector<std::string> split(std::string_view text, char delimiter) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    std::size_t end = text.find(delimiter);
    while (end != std::string_view::npos) {
        parts.emplace_back(text.substr(start, end - start));
        start = end + 1;
        end = text.find(delimiter, start);
    }
    parts.emplace_back(text.substr(start));  // the field after the last delimiter
    return parts;
}

std::string join(const std::vector<std::string>& parts, std::string_view separator) {
    std::string result;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) {
            result += separator;
        }
        result += parts[i];
    }
    return result;
}

bool is_palindrome(std::string_view text) {
    // Keep only the letters and digits, in lower case, then compare that string with itself read
    // backwards.
    std::string normalized;
    for (const char c : text) {
        if (is_letter_or_digit(c)) {
            normalized += to_lower_char(c);
        }
    }
    return std::equal(normalized.begin(), normalized.end(), normalized.rbegin());
}

std::string caesar_shift(std::string_view text, int shift) {
    // Reduce any shift, including negative and very large ones, to the equivalent offset 0..25.
    const int offset = ((shift % kAlphabetSize) + kAlphabetSize) % kAlphabetSize;

    std::string result;
    result.reserve(text.size());
    for (const char c : text) {
        if (c >= 'a' && c <= 'z') {
            result += rotate_letter(c, 'a', offset);
        } else if (c >= 'A' && c <= 'Z') {
            result += rotate_letter(c, 'A', offset);
        } else {
            result += c;
        }
    }
    return result;
}

std::string to_roman(int number) {
    if (number < kMinRoman || number > kMaxRoman) {
        throw std::out_of_range("to_roman: " + std::to_string(number) +
                                " is outside the supported range 1-3999");
    }
    std::string numeral;
    int remaining = number;
    for (const auto& [value, symbol] : kRomanDigits) {
        while (remaining >= value) {
            numeral += symbol;
            remaining -= value;
        }
    }
    return numeral;
}

int from_roman(std::string_view numeral) {
    int total = 0;
    std::size_t position = 0;
    for (const auto& [value, symbol] : kRomanDigits) {
        while (numeral.substr(position, symbol.size()) == symbol) {
            total += value;
            position += symbol.size();
        }
    }
    // The loop above also accepts some malformed numerals, e.g. "IIII" as 4. Requiring that every
    // character was consumed, and that converting the total back gives exactly the input, rejects
    // everything except the one standard spelling of each value.
    const bool consumed_all = position == numeral.size();
    const bool in_range = total >= kMinRoman && total <= kMaxRoman;
    if (!consumed_all || !in_range || to_roman(total) != numeral) {
        throw std::invalid_argument("from_roman: \"" + std::string(numeral) +
                                    "\" is not a valid Roman numeral");
    }
    return total;
}

}  // namespace toolkit::text
