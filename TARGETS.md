# Named targets

`./build <target> [words...] [--flags] [-j N]` builds one target instead of everything. With
no target on the command line, a build does what it always did: every registered task, and no
target's commands. Existing build scripts don't change.

```cpp
Build build(".build", "clang++", argc, argv);
build.defineArg<bool>("verbose");          // a switch: `--verbose`, no value
build.parseArgs();

Task& game = /* ... a Binary task ... */;
Target& cook = build.target("cook", "cook every stale asset");
cook.depends_on(packager_binary)           // built first, with everything it needs
    .run(Command({".build/bin/packager", "cook", "--project", "game.yaml"}));

Target& package = build.target("package", "cook, pack and lay out dist/<profile>/");
package.after(cook)                        // cook's tasks and commands come first
       .depends_on(game);

// `./build package release`: known at configure time, so a recipe can configure for it.
if (build.selectedTarget() == "package") {
    const std::vector<std::string> words = build.targetArgs();   // {"release"}
}
build.build();
```

- **The target** is the first word on the command line that isn't a flag or a flag's value.
  `-j` and every `--flag` take the next argument as their value. The exception is a flag
  defined as `bool`, which takes none, so define those before calling `selectedTarget()` or
  `targetArgs()`.
- **What runs:**
  1. The build covers only the tasks the target (and the targets it comes `after`)
     `depends_on`, plus everything those need.
  2. Then each target's commands run, in the order they were added and dependencies first.
     Each target runs once. Commands go through the shell (`Command::run`), so their output
     streams to the terminal.
  3. The first command that exits non-zero stops the build with its exit code (1 if a signal
     killed it).
- **`compile_commands.json`** still lists every registered object, so building one target
  doesn't shrink what an editor sees.
- **`./build help`** lists the targets with their descriptions. An unknown target is an
  error (exit 2) that lists them too.
- **Rules:** target names are unique, can't start with `-`, and can't be `help`. A cycle of
  `after` is fatal.

Test: `sh tests/targets.sh` builds `tests/targets.cpp` in a temp directory and checks seven
cases:

1. the default build;
2. a target building only its subgraph;
3. words and flags reaching configure time;
4. `after` ordering;
5. a failing command's exit code;
6. an unknown target;
7. `help`.
