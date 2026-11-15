#include "../build.hpp"
#include <stdexcept>

struct Example {
        static constexpr std::string_view id = "example";
        struct Options {};
        struct Exports {
                Task& object;
        };
        static Exports configure(Component& component, const Options&) {
            auto& group = component.addGroup();
            group.addCompileFlag("-std=c++23");
            return {group.addTask(Output(Object(component.source("value.cpp"))))};
        }
};
struct Invalid {};
static_assert(BuildRecipe<Example>);
static_assert(!BuildRecipe<Invalid>);

int main(int argc, char** argv) {
    initLog(4096);
    Build build(".build", "clang++", argc, argv);
    std::filesystem::create_directories("inputs");
    if (!std::filesystem::exists("inputs/value.cpp")) {
        std::ofstream("inputs/value.cpp") << "int value() { return 42; }\n";
        std::ofstream("inputs/main.cpp") << "int value(); int main() { return value() == 42 ? 0 : 1; }\n";
    }
    auto example = build.component<Example>({.root = "inputs"});
    bool rejected = false;
    try {
        build.component<Example>({.root = "inputs"});
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    if (!rejected)
        return 1;
    auto& app = build.addGroup();
    auto& main = app.addTask(Output(Object("inputs/main.cpp")));
    app.addTask(Output(Binary("example")), {main, example.object});
    build.build();
    return std::filesystem::exists(".build/example/inputs/value.o") &&
                   !std::filesystem::exists(".build/inputs/value.o")
               ? 0
               : 1;
}
