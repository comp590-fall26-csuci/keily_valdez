# GoogleTest Showcase

A small C++17 project that shows how to test code with [GoogleTest](https://github.com/google/googletest)
and GoogleMock. The code under test is a library of math and utility functions; the tests are
organized so that each test file demonstrates a different group of GoogleTest features.

## Quick start

```bash
make              # configure and build (Debug)
make test         # build what changed, then run every test
```

`make` is optional: the Makefile only calls `./build.sh` and `./run_tests.sh`, which can be run
directly.

Requirements: CMake 3.25 or newer, a C++17 compiler and bash (on Windows, Git Bash). GoogleTest
1.18.0 is downloaded automatically the first time CMake configures the project, so the first
build needs internet access.

On Debian 12 (bookworm) or newer, install the tools with:

```bash
sudo apt-get install --no-install-recommends build-essential cmake ca-certificates
```

`ca-certificates` is needed for CMake to download GoogleTest over HTTPS. Debian 11 is not
supported, because its CMake (3.18) is too old.

The project has been built and tested with no compiler warnings on:

- Windows: MSVC (Visual Studio 2026) and MinGW-w64 GCC 9.2
- Debian 12: GCC 12.2 and CMake 3.25.1
- Debian 13: GCC 14.2 and CMake 3.31.6

## The library

| Header | Contents |
|---|---|
| `toolkit/math_utils.hpp` | `factorial`, `fibonacci`, `is_prime`, `primes_up_to` (sieve of Eratosthenes), `prime_factors`, `collatz_steps` |
| `toolkit/statistics.hpp` | `mean`, `median`, `variance`, `standard_deviation`, `z_scores` |
| `toolkit/string_utils.hpp` | `to_upper`, `to_lower`, `trim`, `split`, `join`, `is_palindrome`, `caesar_shift`, `to_roman`, `from_roman` |
| `toolkit/fraction.hpp` | `Fraction`: an exact rational number with arithmetic and comparison operators |
| `toolkit/ring_buffer.hpp` | `RingBuffer<T>`: a fixed-capacity FIFO queue that overwrites its oldest element when full |
| `toolkit/monte_carlo.hpp` | `estimate_pi`: a Monte Carlo estimate of pi that takes its random numbers from a `RandomSource` |
| `toolkit/contracts.hpp` | `TOOLKIT_EXPECTS`: a precondition check that, unlike `assert`, stays on in release builds |

Functions validate their arguments and throw standard exceptions, which each header documents.
`RingBuffer::pop()`, `front()` and `back()` instead have a precondition, like
`std::vector::back()`: the buffer must not be empty. Breaking it is a bug in the calling code, so
`TOOLKIT_EXPECTS` prints the failed condition and terminates the program.

## GoogleTest features, by test file

| Test file | Demonstrates |
|---|---|
| `tests/math_utils_test.cpp` | `TEST`; `EXPECT_EQ`, `EXPECT_TRUE`, `EXPECT_FALSE`; `EXPECT_THROW`, `EXPECT_NO_THROW` and `ThrowsMessage`; value-parameterized tests (`TEST_P`) with `Values`, `ValuesIn` and custom test names; `PrintTo`; `EXPECT_PRED1`; container matchers (`ElementsAre`, `IsEmpty`, `SizeIs`, `Contains`, `Not`, `Each`, `ContainerEq`); custom matchers with `MATCHER` and `MATCHER_P`; `SCOPED_TRACE`; `SetUpTestSuite`; `GTEST_SKIP` |
| `tests/statistics_test.cpp` | `EXPECT_DOUBLE_EQ` versus `EXPECT_NEAR`; `Pointwise(DoubleNear(...))`; `ASSERT_*` to stop a test early; a parameterized test of a mathematical property |
| `tests/string_utils_test.cpp` | `EXPECT_EQ` on strings and `EXPECT_STRCASEEQ`; `Combine` to test every combination of two parameter lists; a table-driven test suite with named instances; `ASSERT_*` inside a loop |
| `tests/fraction_test.cpp` | Fixtures (`TEST_F`); comparison assertions on a user-defined type; how GoogleTest prints user-defined types; `AssertionResult` helpers; `WhenSorted` |
| `tests/ring_buffer_test.cpp` | Typed tests (`TYPED_TEST`) with a name generator; the `Optional` matcher; death tests (`EXPECT_DEATH`) |
| `tests/monte_carlo_test.cpp` | GoogleMock: `MOCK_METHOD`, `EXPECT_CALL` with `WillOnce`, `WillRepeatedly` and `Times`, `ON_CALL`, `NiceMock`, `StrictMock`; `SetUp()`; a `DISABLED_` test |

All test files are compiled into one executable, `toolkit_tests`, and every test case is also
registered with CTest through `gtest_discover_tests`.

## Building and testing

### Makefile

| Command | Effect |
|---|---|
| `make` or `make build` | Configure and build |
| `make rebuild` | Delete the build directory, then build everything from scratch |
| `make clean` | Delete the build directory |
| `make test` | Build what changed, then run all tests |
| `make help` | List the targets and settings |

Settings are given on the command line: `TYPE` (build type, default `Debug`), `FILTER` (a
GoogleTest filter), `ARGS` (extra arguments for the test executable) and `BUILD_DIR`. For
example: `make test TYPE=Release FILTER='Fraction*'`.

### `build.sh`

```text
./build.sh [-t|--type Debug|Release|RelWithDebInfo|MinSizeRel] [-c|--clean] [--clean-only] [-j|--jobs N]
```

Configures and builds into `build/`. The test executable ends up in `build/bin/<type>/`. CMake
picks the generator (Visual Studio on Windows, Makefiles on Linux and macOS); set
`CMAKE_GENERATOR` to choose another, for example `CMAKE_GENERATOR=Ninja ./build.sh --clean` or
`CMAKE_GENERATOR="MinGW Makefiles" ./build.sh --clean`. Set `BUILD_DIR` to build somewhere else.

### `run_tests.sh`

```text
./run_tests.sh [-t|--type <type>] [-f|--filter <filter>] [--slow] [--ctest] [--no-build] [-- <runner args>]
```

Builds (only what changed) and runs the tests. The exit status is 0 only if every test passed.

| Command | Effect |
|---|---|
| `./run_tests.sh` | Run all tests in a Debug build |
| `./run_tests.sh --type Release` | Build and test the Release configuration |
| `./run_tests.sh --filter 'Fraction*'` | Run only the tests whose names match the filter |
| `./run_tests.sh --slow` | Also run the slow test that is skipped by default |
| `./run_tests.sh --ctest` | Run the tests through CTest, one process per test |
| `./run_tests.sh -- --gtest_shuffle --gtest_repeat=3` | Pass flags to the test executable |
| `./run_tests.sh -- --gtest_also_run_disabled_tests` | Include the `DISABLED_` test |
| `./run_tests.sh --ctest -- --parallel 4` | Pass flags to `ctest` |

## Continuous integration (Gitea Actions)

`.gitea/workflows/build-and-test.yml` builds the project and runs the tests on every push and
pull request, on Debian 12 and Debian 13. Each job runs in the official Node.js image for that
Debian release (`node:24-bookworm-slim` or `node:24-trixie-slim`; `actions/checkout` needs
Node.js). The job installs the build tools with apt, runs `make build`, then runs `make test`
with the slow tests enabled.

The runner needs Docker and internet access, to pull the images, fetch `actions/checkout` and
download GoogleTest. Set `runs-on` in the workflow to a label that your runner provides.

## Project layout

```text
.
├── CMakeLists.txt               root build file
├── cmake/CompilerWarnings.cmake strict warning flags for GCC, Clang and MSVC
├── include/toolkit/             public headers of the library
├── src/                         library sources and their CMakeLists.txt
├── tests/                       GoogleTest files and their CMakeLists.txt (fetches GoogleTest)
├── .gitea/workflows/            Gitea Actions workflow (build and test on Debian)
├── Makefile                     make build / rebuild / clean / test
├── build.sh                     configure and build
└── run_tests.sh                 build and run the tests
```
