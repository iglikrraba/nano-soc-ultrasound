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
# -I../../core1 puts core1_boot.h (struct core1_shared) on the path for every
# target: the daemon reads halt_reason out of the same frozen block, and the
# loader already needs the OCRAM layout from it.
CPPFLAGS += -I. -I../../include -I../../core1 -I../driver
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

udp_ingest: udp_ingest.cpp udp_ingest.hpp $(US_DAEMON_INC)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -o $@ udp_ingest.cpp $(LDFLAGS) $(LDLIBS)

# The test links the implementation without its main().
udp_ingest_test: udp_ingest_test.cpp udp_ingest.cpp udp_ingest.hpp \
		$(US_DAEMON_INC)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -DUS_UDP_INGEST_NO_MAIN \
		-o $@ udp_ingest_test.cpp udp_ingest.cpp $(LDFLAGS) $(LDLIBS)

# Cross-checks us_csr_map.h against us_beamformer_uapi.h: ioctl encodings,
# GIC IDs and the pool layout. Compile-time asserts do most of the work.
uapi_abi_test: uapi_abi_test.cpp ../../include/us_beamformer_uapi.h \
		../../include/us_csr_map.h
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -o $@ uapi_abi_test.cpp

# udp_ingest_test streams multi-angle bursts (up to 7 MB) through loopback and
# documents a 4 MiB SO_RCVBUF floor, raised by setup_rt_ingest.sh. A host with
# the stock net.core.rmem_max (212 KB) can lose a burst under load; that is a
# kernel-setting failure, not a code failure. check() therefore skips it with a
# loud message only when rmem_max is below the documented floor, and fails on
# any loss when the host is configured. check-ingest is the strict version.
check: udp_ingest_test uapi_abi_test core1_load_test us_daemon_test
	./uapi_abi_test
	@rmem=$$(cat /proc/sys/net/core/rmem_max 2>/dev/null || echo 0); \
	if ./udp_ingest_test; then \
		:; \
	elif [ "$$rmem" -lt 4194304 ]; then \
		echo "SKIP udp_ingest_test: rmem_max=$$rmem < 4194304 (run setup_rt_ingest.sh)"; \
	else \
		echo "FAIL udp_ingest_test with rmem_max=$$rmem"; exit 1; \
	fi
	./core1_load_test
	./us_daemon_test

check-ingest: udp_ingest_test
	./udp_ingest_test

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
# -I../../core1 comes from CPPFLAGS so the OCRAM layout has one definition.
core1_load: core1_loader.cpp core1_loader.hpp ../../core1/core1_boot.h
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -o $@ core1_loader.cpp $(LDFLAGS)

core1_load_test: core1_load_test.cpp core1_loader.cpp core1_loader.hpp \
		../../core1/core1_boot.h
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -DUS_CORE1_LOADER_NO_MAIN \
		-o $@ core1_load_test.cpp core1_loader.cpp $(LDFLAGS)

clean:
	rm -f udp_ingest udp_ingest_test uapi_abi_test core1_load core1_load_test \
		us_daemon us_daemon_test us_daemon.arm us_daemon_test.arm

.PHONY: all check check-cross check-ingest clean
