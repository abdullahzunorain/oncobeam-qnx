#include "core_engine.hpp"
#include "qnx_runtime.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

namespace {

std::string resolve_self_exe(const char* argv0) {
#ifdef __QNX__
    std::ifstream exefile("/proc/self/exefile");
    if (exefile.is_open()) {
        std::string path;
        std::getline(exefile, path);
        while (!path.empty() && (path.back() == '\n' || path.back() == '\r' || path.back() == '\0')) {
            path.pop_back();
        }
        if (!path.empty()) {
            return path;
        }
    }
#endif
    std::string fallback = (argv0 && argv0[0] != '\0') ? std::string(argv0) : std::string("QNX-hackathon");
    if (fallback.find('/') == std::string::npos) {
        fallback = "./" + fallback;
    }
    return fallback;
}

void print_usage(const char* prog) {
    std::printf(
        "OncoBeam-QNX — Conformal-AI Robotic Radiotherapy Beam-Gating Interlock (QNX 8.0)\n"
        "Usage: %s [--role supervisor|interlock|sim|ml|selftest] [--port 8080]\n"
        "  (no args)        Launch full 4-process QNX microkernel stack + HTTP HMI on :8080\n"
        "  --role selftest  Run deterministic 10,000-tick IEC 62304 verification suite\n"
        "  --role interlock Start Priority-60 Vital /dev/linac/beam Resource Manager\n"
        "  --role sim       Start Priority-35 200 Hz Respiratory Tumor Physics Simulator\n"
        "  --role ml        Start Priority-20 Crash-Isolated Conformal-AI Predictor\n",
        prog);
}

} // namespace

int main(int argc, char* argv[]) {
    std::string role = "supervisor";
    uint16_t port = oncobeam::kDefaultHttpPort;

    for (int i = 1; i < argc; ++i) {
        if ((std::strcmp(argv[i], "--role") == 0 || std::strcmp(argv[i], "-r") == 0) && i + 1 < argc) {
            role = argv[++i];
        } else if ((std::strcmp(argv[i], "--port") == 0 || std::strcmp(argv[i], "-p") == 0) && i + 1 < argc) {
            int p = std::atoi(argv[++i]);
            if (p > 0 && p < 65536) {
                port = static_cast<uint16_t>(p);
            }
        } else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }

    if (role == "selftest") {
        return oncobeam::run_builtin_selftest();
    }
    if (role == "interlock") {
        return oncobeam::run_beam_interlock_role();
    }
    if (role == "sim") {
        return oncobeam::run_patient_sim_role();
    }
    if (role == "ml") {
        return oncobeam::run_ml_predictor_role();
    }
    if (role == "supervisor") {
        const std::string exe_path = resolve_self_exe(argv[0]);
        return oncobeam::run_supervisor_hmi_role(exe_path.c_str(), port);
    }

    std::fprintf(stderr, "Unknown role: %s\n", role.c_str());
    print_usage(argv[0]);
    return 1;
}
