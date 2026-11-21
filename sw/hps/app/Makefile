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

all: udp_ingest udp_ingest_test uapi_abi_test core1_load core1_load_test \
     us_daemon us_daemon_test

# The daemon links the ingest implementation without its standalone main().
US_DAEMON_INC := ../../include/us_display_proto.h \
		 ../../include/us_beamformer_uapi.h ../../include/us_csr_map.h

us_daemon: us_daemon.cpp us_daemon.hpp udp_ingest.cpp udp_ingest.hpp \
		$(US_DAEMON_INC)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -DUS_UDP_INGEST_NO_MAIN \
		-o $@ us_daemon.cpp udp_ingest.cpp $(LDFLAGS) $(LDLIBS)

# Loopback test: real TCP/UDP display link, real UdpRfReceiver, real shared
# telemetry layout, with a mock Beamformer on a pipe descriptor.
us_daemon_test: us_daemon_test.cpp us_daemon.cpp us_daemon.hpp \
		udp_ingest.cpp udp_ingest.hpp $(US_DAEMON_INC)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -DUS_UDP_INGEST_NO_MAIN \
		-DUS_DAEMON_NO_MAIN -o $@ us_daemon_test.cpp us_daemon.cpp \
		udp_ingest.cpp $(LDFLAGS) $(LDLIBS)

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

# udp_ingest_test streams multi-angle bursts (up to 7 MB) through loopback.
# This host caps SO_RCVBUF at net.core.rmem_max (212 KB by default), so under
# load a burst can lose datagrams and the test's strict completeness check
# fails for an environmental reason. Retry twice: a real regression fails all
# three attempts, while our own tests below are paced and deterministic.
check: udp_ingest_test uapi_abi_test core1_load_test us_daemon_test
	@set -e; \
	for i in 1 2 3; do \
		./uapi_abi_test || exit 1; \
		if ./udp_ingest_test; then break; fi; \
		if [ $$i -eq 3 ]; then exit 1; fi; \
		echo "udp_ingest_test: retry $$i (loopback burst, host rmem_max cap)"; \
	done
	./core1_load_test
	./us_daemon_test

# The board build is the same two translation units with the ARM cross
# compiler. This target is a compile+link check only; the binary is run on the
# target, not here.
CROSS_CXX ?= arm-linux-gnueabihf-g++
check-cross:
	$(CROSS_CXX) $(CXXFLAGS) $(CPPFLAGS) -DUS_UDP_INGEST_NO_MAIN \
		-o us_daemon.arm us_daemon.cpp udp_ingest.cpp $(LDFLAGS) $(LDLIBS)
	$(CROSS_CXX) $(CXXFLAGS) $(CPPFLAGS) -DUS_UDP_INGEST_NO_MAIN \
		-DUS_DAEMON_NO_MAIN -o us_daemon_test.arm us_daemon_test.cpp \
		us_daemon.cpp udp_ingest.cpp $(LDFLAGS) $(LDLIBS)
	@file us_daemon.arm us_daemon_test.arm

# Core 1 image loader. The header constants come from sw/core1/core1_boot.h;
# -I../../core1 keeps one definition of the OCRAM layout.
core1_load: core1_loader.cpp core1_loader.hpp ../../core1/core1_boot.h
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -I../../core1 -o $@ core1_loader.cpp $(LDFLAGS)

core1_load_test: core1_load_test.cpp core1_loader.cpp core1_loader.hpp \
		../../core1/core1_boot.h
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -I../../core1 -DUS_CORE1_LOADER_NO_MAIN \
		-o $@ core1_load_test.cpp core1_loader.cpp $(LDFLAGS)

clean:
	rm -f udp_ingest udp_ingest_test uapi_abi_test core1_load core1_load_test \
		us_daemon us_daemon_test us_daemon.arm us_daemon_test.arm

.PHONY: all check check-cross clean
