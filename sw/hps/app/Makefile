# SPDX-License-Identifier: GPL-2.0-only
#
# Host build for the HPS ingest path. The same translation units compile for the
# target (arm-linux-gnueabihf-g++); nothing here needs kernel headers, because
# the UAPI header the driver uses is plain C.
#
#   make          build udp_ingest + udp_ingest_test
#   make check    run the loopback burst test
#   make clean
CXX      ?= g++
CXXFLAGS ?= -std=c++20 -O2 -g -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -I. -I../../include
LDFLAGS  +=
LDLIBS   += -pthread

all: udp_ingest udp_ingest_test uapi_abi_test core1_load core1_load_test

udp_ingest: udp_ingest.cpp udp_ingest.hpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -o $@ udp_ingest.cpp $(LDFLAGS) $(LDLIBS)

# The test links the implementation without its main().
udp_ingest_test: udp_ingest_test.cpp udp_ingest.cpp udp_ingest.hpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -DUS_UDP_INGEST_NO_MAIN \
		-o $@ udp_ingest_test.cpp udp_ingest.cpp $(LDFLAGS) $(LDLIBS)

# Cross-checks us_csr_map.h against us_beamformer_uapi.h: ioctl encodings,
# GIC IDs and the pool layout. Compile-time asserts do most of the work.
uapi_abi_test: uapi_abi_test.cpp ../../include/us_beamformer_uapi.h \
		../../include/us_csr_map.h
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -o $@ uapi_abi_test.cpp

check: udp_ingest_test uapi_abi_test core1_load_test
	./uapi_abi_test
	./udp_ingest_test
	./core1_load_test

# Core 1 image loader. The header constants come from sw/core1/core1_boot.h;
# -I../../core1 keeps one definition of the OCRAM layout.
core1_load: core1_loader.cpp core1_loader.hpp ../../core1/core1_boot.h
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -I../../core1 -o $@ core1_loader.cpp $(LDFLAGS)

core1_load_test: core1_load_test.cpp core1_loader.cpp core1_loader.hpp \
		../../core1/core1_boot.h
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -I../../core1 -DUS_CORE1_LOADER_NO_MAIN \
		-o $@ core1_load_test.cpp core1_loader.cpp $(LDFLAGS)

clean:
	rm -f udp_ingest udp_ingest_test uapi_abi_test core1_load core1_load_test

.PHONY: all check clean
