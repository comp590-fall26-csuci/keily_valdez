# Shortcuts for everyday tasks. Each target calls build.sh or run_tests.sh, which do the actual
# work, so `make` and the scripts always behave the same way.
#
#   make               build the project (the same as `make build`)
#   make rebuild       delete the build directory, then build everything from scratch
#   make clean         delete the build directory
#   make test          build what changed, then run all tests
#   make help          show this text
#
# Settings are given on the command line, for example `make test TYPE=Release`:
#   TYPE=<type>        Debug (default), Release, RelWithDebInfo or MinSizeRel
#   FILTER=<filter>    run only the tests matching a GoogleTest filter, e.g. FILTER='Fraction*'
#   ARGS=<arguments>   extra arguments for the test executable, e.g. ARGS='--gtest_repeat=3'
#   BUILD_DIR=<dir>    build directory (default: build)

TYPE ?= Debug
FILTER ?=
ARGS ?=
BUILD_DIR ?= build

# build.sh and run_tests.sh read the build directory from the environment.
export BUILD_DIR

# These targets are tasks, not files, so make must run them every time they are requested.
.PHONY: build rebuild clean test help

# The scripts already compile in parallel. Running the requested targets one after another keeps
# combinations such as `make clean test` in the right order, even with `make -j`.
.NOTPARALLEL:

build:
	bash ./build.sh --type '$(TYPE)'

rebuild:
	bash ./build.sh --clean --type '$(TYPE)'

clean:
	bash ./build.sh --clean-only

# run_tests.sh builds before it runs the tests, so `test` does not need to depend on `build`.
test:
	bash ./run_tests.sh --type '$(TYPE)' $(if $(FILTER),--filter '$(FILTER)') $(if $(ARGS),-- $(ARGS))

# Prints the comment block at the top of this file.
help:
	@sed -n '/^#/!q; s/^# \{0,1\}//p' $(firstword $(MAKEFILE_LIST))
