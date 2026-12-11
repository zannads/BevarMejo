# Building Bèvar Méjo

This guide covers the current build process for `bemelib` and setup of
`pybeme`. The C++ build instructions follow the repository's
[`bootstrap-bemelib.sh`](../scripts/bootstrap-bemelib.sh) script.

## Requirements

- Git, including submodule support
- CMake 3.22 or later
- A C++17 compiler and the platform's build tools
- [vcpkg](https://learn.microsoft.com/en-us/vcpkg/)
- Python 3.14 and [uv](https://docs.astral.sh/uv/) to work with `pybeme`

The bootstrap script is written for Bash. macOS with Visual Studio Code is the
tested development environment; other platforms may need platform-specific
adjustments.

## Build `bemelib`

Clone the repository and enter it:

```bash
git clone https://github.com/zannads/BevarMejo.git
cd BevarMejo
```

Install and bootstrap vcpkg by following its
[official setup instructions](https://learn.microsoft.com/en-us/vcpkg/). Set
`VCPKG_ROOT` to the vcpkg checkout. For example:

```bash
export VCPKG_ROOT=/path/to/vcpkg
```

Run the project bootstrap script:

```bash
./scripts/bootstrap-bemelib.sh
```

The script initializes and updates the EPANET submodule, then configures and
builds `bemelib` in `bemelib/builds/releases/latest`. The project uses vcpkg
manifest mode to install the dependencies listed in
[`bemelib/vcpkg.json`](../bemelib/vcpkg.json).

The standalone EPANET build is disabled by default in the bootstrap script.
EPANET is still compiled from source as part of the `bemelib` build. Pass
`--build-epanet` if you also want the separate EPANET build. Pass `--quiet` to
build against the quiet EPANET worktree.

### Advanced CMake options

The bootstrap script builds the default release. To configure manually, use
`bemelib` as the CMake source directory:

```bash
cmake -S bemelib -B bemelib/builds/releases/latest \
  -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build bemelib/builds/releases/latest --config Release
```

`BEME_OUT_STYLE` can be set to `snake_case`, `Sentence case`, `CamelCase`,
`kebab-case`, or `pascalCase` to change the output JSON key style. Set
`EPANET_ROOT` only when using an EPANET source checkout outside the project's
submodule.

The current version is read from `bemelib/vcpkg.json`; it cannot be selected
with a `PROJECT_VERSION` CMake option. To build an older release, check out its
matching repository revision and use the build instructions from that
revision.

## Set up `pybeme`

`pybeme` requires Python 3.14. From the `pybeme` directory, sync its declared
dependencies and install the project into the environment:

```bash
cd pybeme
uv sync
```

## Versioning

See [Versioning](versioning.md) for the version format and release conventions.
