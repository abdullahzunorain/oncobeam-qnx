ifndef QCONFIG
QCONFIG=qconfig.mk
endif
include $(QCONFIG)

NAME=QNX-hackathon

# Multi-module C++17 sources for OncoBeam-QNX
EXTRA_INCVPATH += $(PROJECT_ROOT)/src
EXTRA_SRCVPATH += $(PROJECT_ROOT)/src

# QnxRecMake requires explicit filenames (without subdirectory prefix) in SRCS
SRCS = QNX-hackathon.cpp core_engine.cpp beam_interlock.cpp patient_sim.cpp ml_predictor.cpp hmi_server.cpp

# QNX SDP 8.0 requires CXXFLAGS + gnu++17 / _QNX_SOURCE for POSIX + Neutrino extensions
CXXFLAGS += -std=gnu++17 -D_QNX_SOURCE -O2 -Wall -Wextra -Wno-unused-parameter

# QNX 8.0 native libraries:
# - slog2  : Structured kernel/system logging (slog2_register, slog2f)
# - socket : io-sock BSD networking stack for Hospital HMI HTTP server
# - m      : Math library (hypot, sin, cos, exp)
# Note: resmgr, dispatch, Neutrino IPC, and pthread live in QNX libc.
LIBS += slog2 socket m

# This has to be included last
include $(MKFILES_ROOT)/qtargets.mk
