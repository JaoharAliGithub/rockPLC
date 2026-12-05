# rockPLC

Ladder-logic (Rockwell L5X) parser and scanner runtime, written in C++23.

## Requirements

- CMake 3.28+ and Ninja
- GCC 14+ or Clang 21+ (anything with `<print>` support)
- clang-format 18+ (optional, for the `format` targets)

pugixml is fetched automatically at configure time.

## Build

```sh
cmake --preset debug          # or: release, asan, clang-debug, clang-release
cmake --build --preset debug
ctest --preset debug
```

Or run configure + build + test in one step:

```sh
cmake --workflow --preset debug
```

Binaries land in `build/<preset>/`:

```sh
./build/debug/rockplc path/to/project.L5X
```

## Formatting

C++ is formatted with clang-format (`.clang-format`, LLVM style, 80 columns).
JSON, YAML and Markdown are formatted with Prettier (`.prettierrc.json`).

```sh
cmake --build --preset debug --target format        # rewrite in place
cmake --build --preset debug --target format-check  # fail if anything differs
```

## Editor

Open the folder with VS Code's Remote - WSL extension. `.vscode/settings.json`
enables format-on-save (clangd for C++, Prettier for everything else) and
points clangd at `build/debug/compile_commands.json`. The recommended
extensions are listed in `.vscode/extensions.json`.

## Options

| CMake option                  | Default | Effect                              |
| ----------------------------- | ------- | ----------------------------------- |
| `ROCKPLC_WARNINGS_AS_ERRORS`  | OFF     | Add `-Werror`                       |
| `ROCKPLC_SANITIZE`            | OFF     | Build with ASan + UBSan             |
| `ROCKPLC_BUILD_TESTS`         | ON      | Build and register the CTest suite  |
