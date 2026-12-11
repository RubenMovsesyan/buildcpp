// Named targets (TARGETS.md): a build script for tests/targets.sh, which builds it into a
// disposable directory and runs it with different arguments, checking the files it leaves.
#include "../build.hpp"

#include <fstream>
#include <stdexcept>

int main(int argc, char** argv) {
    initLog(4096);
    Build build(".build", "clang++", argc, argv);
    build.defineArg<bool>("verbose");
    build.defineArg<std::string>("label");
    build.parseArgs();

    std::filesystem::create_directories("inputs");
    if (!std::filesystem::exists("inputs/a.cpp")) {
        std::ofstream("inputs/a.cpp") << "int main() { return 0; }\n";
        std::ofstream("inputs/b.cpp") << "int main() { return 0; }\n";
    }

    // What configure time saw, for the runner to check.
    std::ofstream("configure.txt") << "target=" << build.selectedTarget() << "\n"
                                   << "words=" << [&] {
                                          std::string words;
                                          for (const std::string& word : build.targetArgs()) {
                                              words += (words.empty() ? "" : ",") + word;
                                          }
                                          return words;
                                      }() << "\n"
                                   << "verbose=" << build.arg<bool>("verbose").value_or(false) << "\n"
                                   << "label=" << build.arg<std::string>("label").value_or("") << "\n";

    auto& group = build.addGroup();
    group.addCompileFlag("-std=c++23");
    Task& a = group.addTask(Output(Binary("bin_a")), {group.addTask(Output(Object("inputs/a.cpp")))});
    group.addTask(Output(Binary("bin_b")), {group.addTask(Output(Object("inputs/b.cpp")))});

    build.target("only_a", "builds bin_a, then says so").depends_on(a).run(Command({"echo", "ran", ">", "ran.txt"}));
    Target& first = build.target("first", "appends first").run(Command({"echo", "first", ">>", "order.txt"}));
    Target& second = build.target("second", "appends second, after first").after(first).run(Command({"echo", "second", ">>", "order.txt"}));
    build.target("third", "after first and second: first runs once").after(first).after(second).run(Command({"echo", "third", ">>", "order.txt"}));
    build.target("fails", "exits 3, and runs nothing after").run(Command({"exit", "3"})).run(Command({"echo", "after", ">", "after.txt"}));

    bool rejected = false;
    try {
        build.target("first");
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    if (!rejected) {
        return 10;
    }
    build.build();
    return 0;
}
