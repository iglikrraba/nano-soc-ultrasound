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

all: udp_ingest udp_ingest_test uapi_abi_test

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

check: udp_ingest_test uapi_abi_test
	./uapi_abi_test
	./udp_ingest_test

clean:
	rm -f udp_ingest udp_ingest_test uapi_abi_test

.PHONY: all check clean
