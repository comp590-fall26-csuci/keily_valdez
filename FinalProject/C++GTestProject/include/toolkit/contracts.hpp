// Precondition checks for operations whose misuse is a programming error.
//
// Most functions in this library validate their arguments and throw an exception for values they
// cannot handle, because such values often come from user input. A few operations instead have
// preconditions that the caller must guarantee, like their standard-library counterparts:
// RingBuffer::pop() must not be called on an empty buffer, just as std::vector::back() must not
// be called on an empty vector. Breaking a precondition is a bug in the calling code, so
// TOOLKIT_EXPECTS reports it and terminates the program instead of continuing in a broken state.
//
// Unlike assert(), these checks are not removed in release builds.
#pragma once

#include <cstdio>
#include <cstdlib>

namespace toolkit::detail {

/// Prints which precondition failed and where, then aborts the program.
/// Called by TOOLKIT_EXPECTS; not meant to be called directly.
[[noreturn]] inline void precondition_failed(const char* expression, const char* file, int line) {
    std::fprintf(stderr, "Precondition failed: %s (%s:%d)\n", expression, file, line);
    std::abort();
}

}  // namespace toolkit::detail

/// Terminates the program with a message naming `condition` if `condition` is false.
/// It is a macro rather than a function so that it can capture the condition's source text and
/// the file and line where the check is written.
#define TOOLKIT_EXPECTS(condition)      \
    ((condition) ? static_cast<void>(0) \
                 : ::toolkit::detail::precondition_failed(#condition, __FILE__, __LINE__))
