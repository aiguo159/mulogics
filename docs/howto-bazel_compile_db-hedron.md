# Bazel Compile Database With Hedron

This note describes how to generate `compile_commands.json` for clangd and
clang-tidy from Bazel using Hedron's compile commands extractor.

## Why

`clangd` works best when it sees the same compile command that Bazel uses: the
compiler, `-std`, `-D`, `-I`, `-isystem`, generated include paths, and toolchain
flags. A Bazel-generated `compile_commands.json` is more reliable than manually
maintaining include paths in `.clangd`.

## Add The Extractor

Add the extractor as a development dependency in `MODULE.bazel`:

```starlark
# Hedron's Compile Commands Extractor for Bazel
# https://github.com/hedronvision/bazel-compile-commands-extractor
bazel_dep(name = "hedron_compile_commands", dev_dependency = True)
git_override(
    module_name = "hedron_compile_commands",
    remote = "https://github.com/hedronvision/bazel-compile-commands-extractor.git",
    commit = "abb61a688167623088f8768cc9264798df6a9d10",
)

# Bazel 9 no longer provides native py_binary; Hedron uses it internally.
bazel_dep(name = "rules_python", version = "1.7.0")
```

Replace the commit with the current `main` commit from the extractor project when
updating the dependency.

Add a root `BUILD.bazel` target for this workspace:

```starlark
load("@hedron_compile_commands//:refresh_compile_commands.bzl", "refresh_compile_commands")

refresh_compile_commands(
    name = "refresh_compile_commands",
    exclude_external_sources = True,
    exclude_headers = "external",
)
```

The `exclude_*` options keep external dependency compile actions out of the
database. This avoids known extractor edge cases in external header actions and
keeps the resulting file focused on this source tree.

## Generate The Database

Run Bazel from an out-of-source build directory, not from `mux-src`.

For the GCC debug build:

```bash
cd ../mux-bld-dbg
ln -sf ../mux-src/BUILD.bazel BUILD.bazel
bazel run //:refresh_compile_commands -- --config=dbg
```

For the Clang build:

```bash
cd ../mux-bld-clo
ln -sf ../mux-src/BUILD.bazel BUILD.bazel
bazel run //:refresh_compile_commands -- --config=dbg
```

For optimized Clang flags:

```bash
cd ../mux-bld-clo
ln -sf ../mux-src/BUILD.bazel BUILD.bazel
log=refresh_compile_commands.log
bazel run --noshow_progress --noshow_loading_progress \
    --ui_event_filters=-info,-warning,-stdout,-stderr \
    //:refresh_compile_commands -- --config=opt > "$log" 2>&1 \
    || { tail -80 "$log"; exit 1; }
```

The command above keeps normal successful refreshes quiet and stores full output
in `mux-bld-clo/refresh_compile_commands.log`. If the refresh fails, it prints
the last 80 log lines before returning the failure.

The second `--` is intentional. Flags after it are passed to the extractor so it
analyzes the build with the same Bazel configuration used during normal builds.
Bazel 9 compatibility for Hedron's current native `py_binary` / `cc_*` usage is
set in `bazelrc.common` with `common --incompatible_autoload_externally=...`, so
both the outer `bazel run` and the extractor's internal Bazel queries inherit it.

The extractor writes `compile_commands.json` at the active Bazel workspace root.
When running from `mux-bld-clo/`, that means `mux-bld-clo/compile_commands.json`.
Refresh it after changing `BUILD.bazel` files, toolchain flags, generated
sources, or other build settings that affect compile actions.

## Source And Build Directories

This project keeps source files in `mux-src/` and builds from separate linked
build directories such as `mux-bld-dbg/`, `mux-bld-opt/`, and `mux-bld-clo/`.
It is fine to open `mux-src/` in VS Code while keeping the generated
`compile_commands.json` in the build directory.

For example, if the Clang build generates the database in `mux-bld-clo/`, add a
symlink from the source tree:

```bash
cd mux-src
ln -sf ../mux-bld-clo/compile_commands.json compile_commands.json
```

Then configure clangd as if the database is in the VS Code workspace root:

```yaml
CompileFlags:
    CompilationDatabase: .
```

clangd follows the symlink. The important detail is the content of the database:
each entry has a `directory` field, and paths in the compile command are resolved
relative to that directory. This works when the build directory has the source
links used by the Bazel build and the `file` / `command` paths resolve correctly
from there.

Check a representative entry with:

```bash
cd mux-src
jq '.[0] | {directory, file, command}' compile_commands.json
```

Choose one compile database as the editor model at a time. For example, point the
symlink at `mux-bld-clo/compile_commands.json` when clangd diagnostics should
match the Clang/libc++ build. If the symlink target changes, restart clangd or
reload VS Code if stale diagnostics remain.

## Configure clangd

If `compile_commands.json` is written to the workspace root, `.clangd` can point
there:

```yaml
CompileFlags:
  CompilationDatabase: .
```

Once this is working, prefer removing manual include-path guesses from
`CompileFlags.Add`; the compile database should carry Bazel's real compiler
flags.

For VS Code with the `llvm-vs-code-extensions.vscode-clangd` extension, set
clangd arguments in workspace or user settings:

```json
{
    "clangd.arguments": [
        "--compile-commands-dir=${workspaceFolder}",
        "--query-driver=/usr/bin/clang++*,/usr/lib/llvm-21/bin/clang++*",
        "--header-insertion=never"
    ]
}
```

`--query-driver` allows clangd to ask the compiler driver for builtin system
include paths, including libc++ and Clang's resource headers.

## Use With clang-tidy

After generating the database:

```bash
clang-tidy -p . mul/base/defs.hpp
```

If running from a different directory, pass the directory that contains
`compile_commands.json` to `-p`.

## Troubleshooting

If clangd still reports missing standard headers, check that the compile command
for the file uses the intended compiler and standard library:

```bash
grep -n "mul/base/xio.h" compile_commands.json
```

For Clang/libc++, the command should include the Clang compiler and the relevant
libc++ flags, such as `-stdlib=libc++` or explicit `-isystem` paths from the
Bazel configuration.

If files added to Bazel are not visible to clangd, rerun the refresh command.
clangd normally reloads `compile_commands.json` automatically, but restarting the
language server or reloading VS Code can clear stale diagnostics.
