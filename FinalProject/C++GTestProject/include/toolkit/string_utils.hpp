// String helpers: case conversion, trimming, splitting and joining, palindromes, the Caesar cipher
// and Roman numerals. Letters are ASCII letters; other bytes, such as parts of UTF-8 characters,
// are copied unchanged.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace toolkit::text {

/// Returns a copy of `text` with every lower-case letter converted to upper case.
[[nodiscard]] std::string to_upper(std::string_view text);

/// Returns a copy of `text` with every upper-case letter converted to lower case.
[[nodiscard]] std::string to_lower(std::string_view text);

/// Returns `text` without leading and trailing whitespace (spaces, tabs and line breaks).
[[nodiscard]] std::string trim(std::string_view text);

/// Splits `text` at every occurrence of `delimiter`. Empty fields are kept, so the result always has
/// one more element than there are delimiters: split("a,,b", ',') == {"a", "", "b"}.
[[nodiscard]] std::vector<std::string> split(std::string_view text, char delimiter);

/// Concatenates `parts` with `separator` between neighbouring parts. It undoes split():
/// join(split(text, ','), ",") == text.
[[nodiscard]] std::string join(const std::vector<std::string>& parts, std::string_view separator);

/// Returns true if `text` reads the same forwards and backwards, ignoring case and every character
/// that is not a letter or a digit: "A man, a plan, a canal: Panama!" is a palindrome.
[[nodiscard]] bool is_palindrome(std::string_view text);

/// Moves every letter of `text` `shift` places along the alphabet, wrapping around from 'z' to 'a'
/// and keeping upper and lower case; other characters are unchanged. A negative shift moves
/// backwards, so caesar_shift(caesar_shift(text, k), -k) == text.
[[nodiscard]] std::string caesar_shift(std::string_view text, int shift);

/// Converts `number` to upper-case Roman numerals: to_roman(1994) == "MCMXCIV".
/// @throws std::out_of_range if `number` is outside 1..3999, the range standard numerals can express.
[[nodiscard]] std::string to_roman(int number);

/// Parses an upper-case Roman numeral written in standard form: from_roman("MCMXCIV") == 1994.
/// Non-standard spellings such as "IIII" (for IV) or "IC" (for XCIX) are rejected.
/// @throws std::invalid_argument if `numeral` is not a valid Roman numeral.
[[nodiscard]] int from_roman(std::string_view numeral);

}  // namespace toolkit::text
