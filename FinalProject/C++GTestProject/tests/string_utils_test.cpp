// Unit tests for toolkit/string_utils.hpp.
//
// GoogleTest features used in this file:
//   - EXPECT_EQ on std::string, and EXPECT_STRCASEEQ on C strings
//   - The IsEmpty and ElementsAre matchers applied to strings and vectors of strings
//   - Value-parameterized tests with a struct parameter, and with Combine() over two parameters
//   - ASSERT_* inside a loop, to stop at the first failure

#include "toolkit/string_utils.hpp"

#include <ostream>
#include <stdexcept>
#include <string>
#include <tuple>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using toolkit::text::caesar_shift;
using toolkit::text::from_roman;
using toolkit::text::is_palindrome;
using toolkit::text::join;
using toolkit::text::split;
using toolkit::text::to_lower;
using toolkit::text::to_roman;
using toolkit::text::to_upper;
using toolkit::text::trim;
using ::testing::ElementsAre;
using ::testing::IsEmpty;

// ------------------------------------------------------------------------------------------------
// to_upper and to_lower
// ------------------------------------------------------------------------------------------------

// EXPECT_EQ compares std::string objects by their contents.
TEST(CaseConversionTest, ToUpperChangesOnlyLetters) {
    EXPECT_EQ(to_upper("Hello, World 42!"), "HELLO, WORLD 42!");
}

TEST(CaseConversionTest, ToLowerChangesOnlyLetters) {
    EXPECT_EQ(to_lower("Hello, World 42!"), "hello, world 42!");
}

TEST(CaseConversionTest, ResultEqualsTheInputIgnoringCase) {
    // EXPECT_STRCASEEQ compares two C strings, ignoring case. (EXPECT_EQ on two const char*
    // would compare the pointers, not the text they point to.)
    const std::string text = "Mixed Case Text";
    EXPECT_STRCASEEQ(to_upper(text).c_str(), text.c_str());
    EXPECT_STRCASEEQ(to_lower(text).c_str(), text.c_str());
}

// ------------------------------------------------------------------------------------------------
// trim
// ------------------------------------------------------------------------------------------------

TEST(TrimTest, RemovesLeadingAndTrailingWhitespaceOnly) {
    EXPECT_EQ(trim("  \t hello world \n"), "hello world");
}

TEST(TrimTest, LeavesTrimmedTextUnchanged) {
    EXPECT_EQ(trim("already trimmed"), "already trimmed");
}

TEST(TrimTest, WhitespaceOnlyTextBecomesEmpty) {
    EXPECT_THAT(trim(" \t\r\n "), IsEmpty());
    EXPECT_THAT(trim(""), IsEmpty());
}

// ------------------------------------------------------------------------------------------------
// split and join
// ------------------------------------------------------------------------------------------------

TEST(SplitTest, SplitsAtEveryDelimiter) {
    EXPECT_THAT(split("red,green,blue", ','), ElementsAre("red", "green", "blue"));
}

TEST(SplitTest, KeepsEmptyFields) {
    // Leading, trailing and adjacent delimiters produce empty fields, as in a CSV file.
    EXPECT_THAT(split(",a,,b,", ','), ElementsAre("", "a", "", "b", ""));
}

TEST(SplitTest, TextWithoutDelimiterIsASingleField) {
    EXPECT_THAT(split("hello", ','), ElementsAre("hello"));
}

TEST(SplitTest, EmptyTextIsASingleEmptyField) {
    EXPECT_THAT(split("", ','), ElementsAre(""));
}

TEST(JoinTest, PutsTheSeparatorBetweenParts) {
    EXPECT_EQ(join({"a", "b", "c"}, ", "), "a, b, c");
}

TEST(JoinTest, JoiningNothingGivesAnEmptyString) {
    EXPECT_THAT(join({}, ", "), IsEmpty());
}

TEST(JoinTest, UndoesSplit) {
    for (const char* text : {"a,b,c", ",,", "", "no delimiter"}) {
        EXPECT_EQ(join(split(text, ','), ","), text);
    }
}

// ------------------------------------------------------------------------------------------------
// is_palindrome
// ------------------------------------------------------------------------------------------------

TEST(IsPalindromeTest, RecognizesSimplePalindromes) {
    EXPECT_TRUE(is_palindrome("racecar"));
    EXPECT_TRUE(is_palindrome("12321"));
}

TEST(IsPalindromeTest, IgnoresCaseSpacesAndPunctuation) {
    EXPECT_TRUE(is_palindrome("A man, a plan, a canal: Panama!"));
    EXPECT_TRUE(is_palindrome("Was it a car or a cat I saw?"));
}

TEST(IsPalindromeTest, RejectsOtherText) {
    EXPECT_FALSE(is_palindrome("palindrome"));
    EXPECT_FALSE(is_palindrome("ab"));
}

TEST(IsPalindromeTest, TextWithoutLettersOrDigitsIsAPalindrome) {
    // With nothing left to compare, the text reads the same in both directions.
    EXPECT_TRUE(is_palindrome(""));
    EXPECT_TRUE(is_palindrome("?!"));
}

// ------------------------------------------------------------------------------------------------
// caesar_shift
// ------------------------------------------------------------------------------------------------

TEST(CaesarShiftTest, ShiftsLettersForward) {
    EXPECT_EQ(caesar_shift("abc", 1), "bcd");
}

TEST(CaesarShiftTest, WrapsAroundTheEndsOfTheAlphabet) {
    EXPECT_EQ(caesar_shift("xyz", 3), "abc");
    EXPECT_EQ(caesar_shift("abc", -3), "xyz");
}

TEST(CaesarShiftTest, KeepsCaseAndLeavesOtherCharactersAlone) {
    EXPECT_EQ(caesar_shift("Hello, World!", 13), "Uryyb, Jbeyq!");
}

TEST(CaesarShiftTest, Rot13IsItsOwnInverse) {
    const std::string text = "Why did the chicken cross the road?";
    EXPECT_EQ(caesar_shift(caesar_shift(text, 13), 13), text);
}

// The parameter is a (text, shift) pair. Combine() below generates every combination of the
// listed texts and shifts: 4 texts x 7 shifts = 28 tests from a single TEST_P.
class CaesarRoundTripTest : public ::testing::TestWithParam<std::tuple<std::string, int>> {};

TEST_P(CaesarRoundTripTest, ShiftingBackRestoresTheText) {
    const auto& [text, shift] = GetParam();
    EXPECT_EQ(caesar_shift(caesar_shift(text, shift), -shift), text);
}

INSTANTIATE_TEST_SUITE_P(
    TextsAndShifts, CaesarRoundTripTest,
    ::testing::Combine(::testing::Values("", "abcxyz", "Hello, World!", "The Quick Brown Fox"),
                       ::testing::Values(-27, -1, 0, 1, 13, 26, 1000)));

// ------------------------------------------------------------------------------------------------
// to_roman and from_roman
// ------------------------------------------------------------------------------------------------

struct RomanCase {
    int value;
    const char* numeral;
};

void PrintTo(const RomanCase& test_case, std::ostream* out) {
    *out << test_case.value << " = " << test_case.numeral;
}

class RomanNumeralTest : public ::testing::TestWithParam<RomanCase> {};

TEST_P(RomanNumeralTest, ConvertsNumberToNumeral) {
    EXPECT_EQ(to_roman(GetParam().value), GetParam().numeral);
}

TEST_P(RomanNumeralTest, ParsesNumeralToNumber) {
    EXPECT_EQ(from_roman(GetParam().numeral), GetParam().value);
}

// Both tests above run for every row of this table. Each test is named after its numeral, e.g.
// KnownNumerals/RomanNumeralTest.ParsesNumeralToNumber/MCMXCIV.
INSTANTIATE_TEST_SUITE_P(KnownNumerals, RomanNumeralTest,
                         ::testing::Values(RomanCase{1, "I"}, RomanCase{4, "IV"},
                                           RomanCase{9, "IX"}, RomanCase{14, "XIV"},
                                           RomanCase{40, "XL"}, RomanCase{90, "XC"},
                                           RomanCase{400, "CD"}, RomanCase{1994, "MCMXCIV"},
                                           RomanCase{2026, "MMXXVI"},
                                           RomanCase{3999, "MMMCMXCIX"}),
                         [](const ::testing::TestParamInfo<RomanCase>& param_info) {
                             return std::string(param_info.param.numeral);
                         });

class InvalidRomanNumeralTest : public ::testing::TestWithParam<const char*> {};

TEST_P(InvalidRomanNumeralTest, IsRejected) {
    EXPECT_THROW((void)from_roman(GetParam()), std::invalid_argument);
}

INSTANTIATE_TEST_SUITE_P(MalformedInput, InvalidRomanNumeralTest,
                         ::testing::Values("",       // nothing to parse
                                           "IIII",   // 4 is written IV
                                           "VX",     // 5 is written V
                                           "IC",     // 99 is written XCIX
                                           "MMMM",   // 4000 is out of range
                                           "xiv",    // numerals are upper case
                                           "XIV "));  // trailing characters

TEST(ToRomanTest, RejectsNumbersOutsideOneTo3999) {
    EXPECT_THROW((void)to_roman(0), std::out_of_range);
    EXPECT_THROW((void)to_roman(-1), std::out_of_range);
    EXPECT_THROW((void)to_roman(4000), std::out_of_range);
}

TEST(RomanRoundTripTest, EveryNumberSurvivesARoundTrip) {
    for (int number = 1; number <= 3999; ++number) {
        // ASSERT_EQ stops the test at the first mismatch, so a bug produces one failure message
        // instead of thousands.
        ASSERT_EQ(from_roman(to_roman(number)), number) << "numeral: " << to_roman(number);
    }
}

}  // namespace
