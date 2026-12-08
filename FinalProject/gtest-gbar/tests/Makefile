# Unit tests for Guitar, built with Mono and run with NUnit 2.6 on Debian.
#
# One-time setup:
#   sudo apt-get install make mono-devel libnunit-cil-dev nunit-console xvfb xauth
#
#   make          build and run the tests (same as make test)
#   make build    build the test assembly only
#   make clean    remove the build output
#
# The app's sources are compiled straight into the test assembly, so the tests can use its
# internal types (GoogleTestOutputParser, TestStatus) without any change to the app.
# Program.cs is left out: the tests do not need the app's Main.
#
# Mono's WinForms needs an X display even for forms that are never shown, so the tests run
# under xvfb-run. Run "make XVFB_RUN=" to use the display you already have instead.

SRC_DIR   := ../src
BUILD_DIR := bin

MCS      ?= mcs
RESGEN   ?= resgen
NUNIT    ?= nunit-console
XVFB_RUN ?= xvfb-run --auto-servernum

APP_SOURCES  := $(filter-out $(SRC_DIR)/Program.cs,$(wildcard $(SRC_DIR)/*.cs))
TEST_SOURCES := $(wildcard *.cs)

FORM_RESOURCES := $(BUILD_DIR)/Guitar.GuitarForm.resources
TEST_DLL       := $(BUILD_DIR)/GuitarTests.dll

REFERENCES := -r:System.dll -r:System.Configuration.dll -r:System.Data.dll \
              -r:System.Drawing.dll -r:System.Windows.Forms.dll -r:System.Xml.dll \
              -pkg:nunit

# CS0168 and CS0414 are warnings already present in the app's own sources
MCS_FLAGS := -target:library -debug -nowarn:0168,0414

.PHONY: all build test clean

all: test

build: $(TEST_DLL)

$(BUILD_DIR):
	mkdir -p $@

# GuitarForm's InitializeComponent loads its icon from this resource
$(FORM_RESOURCES): $(SRC_DIR)/GuitarForm.resx | $(BUILD_DIR)
	$(RESGEN) $< $@

$(TEST_DLL): $(APP_SOURCES) $(TEST_SOURCES) $(FORM_RESOURCES)
	$(MCS) $(MCS_FLAGS) -out:$@ $(REFERENCES) \
	    -resource:$(FORM_RESOURCES),Guitar.GuitarForm.resources \
	    $(APP_SOURCES) $(TEST_SOURCES)

test: $(TEST_DLL)
	cd $(BUILD_DIR) && $(XVFB_RUN) $(NUNIT) -nologo -labels GuitarTests.dll

clean:
	rm -rf $(BUILD_DIR)
