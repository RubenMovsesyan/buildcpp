// Object output paths: a build script for tests/paths.sh. It runs from project/ and compiles a
// source outside it (../engine/c.cpp), as a game does with --engine ../..; the object must land
// inside .build/, not next to the source.
#include "../build.hpp"

int main(int argc, char** argv) {
    initLog(4096);
    Build build(".build", "clang++", argc, argv);
    build.parseArgs();
    auto& group = build.addGroup();
    group.addCompileFlag("-std=c++23");
    group.addTask(Output(Binary("bin_c")), {group.addTask(Output(Object("../engine/c.cpp")))});
    build.build();
    return 0;
}
