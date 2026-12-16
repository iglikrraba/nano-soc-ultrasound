# SPDX-License-Identifier: GPL-2.0-only
#
# Host build of the CPU reference. On x86-64 this compiles the scalar path; on
# ARM with -mfpu=neon it compiles the SIMD path (see README).
#
#   make          build
#   make check    run the baseline tests
#   make arm      show the cross command (needs arm-linux-gnueabihf-g++)
CXX      ?= g++
CXXFLAGS ?= -std=c++20 -O2 -g -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -I. -I../../include
LDFLAGS  +=

# The target build: hard-float ABI with NEON, which is what the A9 in the
# Cyclone V HPS has. Requires arm-linux-gnueabihf-g++ (see CONTRIBUTING.md
# for the Debian cross-toolchain setup).
CROSS    ?= arm-linux-gnueabihf-
ARMCXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror \
	-march=armv7-a -mfpu=neon -mfloat-abi=hard -D__ARM_NEON

all: cpwc_neon cpwc_neon_test

cpwc_neon: cpwc_neon.cpp cpwc_neon.hpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -o $@ cpwc_neon.cpp $(LDFLAGS)

cpwc_neon_test: cpwc_neon_test.cpp cpwc_neon.cpp cpwc_neon.hpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -DUS_CPWC_NO_MAIN \
		-o $@ cpwc_neon_test.cpp cpwc_neon.cpp $(LDFLAGS)

check: cpwc_neon_test
	./cpwc_neon_test

# Not part of `all`: it fails loudly when the cross toolchain is missing rather
# than silently building the scalar path.
arm: cpwc_neon.cpp cpwc_neon.hpp
	@command -v $(CROSS)g++ >/dev/null || { \
		echo "no $(CROSS)g++ (apt install g++-arm-linux-gnueabihf)"; exit 1; }
	$(CROSS)g++ $(ARMCXXFLAGS) $(CPPFLAGS) -o cpwc_neon.arm cpwc_neon.cpp

clean:
	rm -f cpwc_neon cpwc_neon_test cpwc_neon.arm

.PHONY: all check arm clean
