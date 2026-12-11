# Component recipes (initial API)

Include the caller's `buildcpp/build.hpp` (and `cuda.hpp` if the dependency uses CUDA), then the dependency's recipe header.
The options are the dependency's own (GameEngine's: a toolchain and its registered libraries).
Recipes must not include their own nested buildcpp checkout.

```cpp
auto engine = build.component<gameengine::GameEngine>({
    .root = "external/GameEngine",
    .options = {.toolchain = toolchain, .libraries = &libraries},
});
```

A recipe satisfies `BuildRecipe`: `id` is a string-like stable identity,
`Options` and `Exports` are types, and static `configure(Component&, const Options&)`
returns `Exports`. Options default-initialize when omitted. Configure registers
work; only the parent calls `Build::build()`.

`Component::source(path)` resolves against the supplied source root, relative to
its caller's working directory. `Component::addGroup()` creates a group whose
artifacts live under `<build directory>/<recipe id>/`. Exports can contain task
and group references; Build owns their lifetime. Recipe ids must be nonempty
single path components. Repeated registration throws `std::invalid_argument`.

This first slice retains explicit Task dependencies and BuildGroup configuration.
It does not yet add target handles, exported usage requirements, nested component
registration, or library-aware linking. Consumers still wire object dependencies
and consumer flags explicitly. Artifact isolation is per component, not per group
or configuration. Imported build recipe headers participate in self-rebuilding.

Run the focused fixture in a disposable directory (it creates inputs and .build):

```sh
clang++ -std=c++23 /absolute/path/to/buildcpp/tests/component.cpp -o /tmp/component-test/build
cd /tmp/component-test
./build
.build/bin/example
./build  # no compile/link commands on the second invocation
```

Create `/tmp/component-test` before compiling. The fixture checks concept
acceptance/rejection, duplicate registration, isolated outputs and linking a
component object into a parent executable.

## Optional CUDA helper

`cuda.hpp` includes the core build header. `buildcpp::cuda::find()` returns an
optional Toolkit; `require()` throws if none is found. Discovery checks CUDA_PATH,
/opt/cuda and /usr/local/cuda for include/cuda.h. It does not probe the driver/GPU.

`Toolkit::configureDriver(group)` adds the toolkit include directory and libcuda.
Engine feature defines belong to the engine recipe, not this helper.

`Toolkit::ptxCommand(source, output, architecture, includes, compiler)` returns a
clang device-only PTX command (default compiler clang++). It validates runtime
headers and libdevice, requires an NVPTX-capable clang, and does not invoke nvcc
or link libcudart. The caller owns output directories and task staleness, as with
other Command outputs. Compiler/toolkit compatibility is diagnosed by clang.

## Named targets

`./build <target> [words...]`: see TARGETS.md.
