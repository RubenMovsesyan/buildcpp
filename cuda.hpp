#pragma once

#include "build.hpp"

namespace buildcpp::cuda {

// Discovery validates toolkit files, not the presence of a running NVIDIA driver.
struct Toolkit {
    std::filesystem::path root;

    std::filesystem::path includeDirectory() const { return root / "include"; }

    void configureDriver(BuildGroup &group) const {
        group.addInclude(Include<Direct>(includeDirectory()));
        group.addLink(Link<Dependency>("cuda"));
    }

    Command ptxCommand(const std::filesystem::path &source, const std::filesystem::path &output, const std::string &architecture,
                       const std::vector<std::filesystem::path> &includes = {}, const std::string &compiler = "clang++") const {
        if (!std::filesystem::exists(includeDirectory() / "cuda_runtime.h") || !std::filesystem::exists(root / "nvvm/libdevice/libdevice.10.bc")) {
            throw std::runtime_error("CUDA device compilation requires cuda_runtime.h and nvvm/libdevice/libdevice.10.bc at " + root.string());
        }
        Command command(
            {compiler, "-x", "cuda", "--cuda-path=" + root.string(), "--cuda-gpu-arch=" + architecture, "--cuda-device-only", "-S", "-O3"});
        for (const auto &include : includes)
            command.push_back("-I" + include.string());
        command.push_back(source.string());
        command.push_back("-o");
        command.push_back(output.string());
        return command;
    }
};

inline std::optional<Toolkit> find() {
    const char *env = std::getenv("CUDA_PATH");
    for (const std::string &candidate : std::vector<std::string>{env ? env : "", "/opt/cuda", "/usr/local/cuda"}) {
        if (!candidate.empty() && std::filesystem::exists(std::filesystem::path(candidate) / "include/cuda.h")) {
            return Toolkit{std::filesystem::absolute(candidate).lexically_normal()};
        }
    }
    return std::nullopt;
}

inline Toolkit require() {
    auto toolkit = find();
    if (!toolkit)
        throw std::runtime_error("CUDA not found: set CUDA_PATH or install to /opt/cuda or /usr/local/cuda (needs include/cuda.h)");
    return *toolkit;
}

} // namespace buildcpp::cuda
