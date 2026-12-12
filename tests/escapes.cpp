// Text the build passes through: a build script for tests/escapes.sh. A define with quotes in
// it must come out of compile_commands.json as valid JSON, and a compiler error quoting a
// printf format ("%s") must be logged as text, not used as a format.
#include "../build.hpp"

#include <cstring>

int main(int argc, char** argv) {
    initLog(4096);
    const bool broken = argc > 1 && std::strcmp(argv[1], "broken") == 0;
    Build build(".build", "clang++", 1, argv);
    build.parseArgs();
    auto& group = build.addGroup();
    group.addCompileFlag("-std=c++23");
    group.addCompileFlag("'-DGREETING=\"hello, world\"'");
    group.addTask(Output(Binary("bin_ok")), {group.addTask(Output(Object(broken ? "broken.cpp" : "ok.cpp")))});
    build.build();
    build.exportCompileCommands();
    return 0;
}
