#!/bin/bash
set -e

# We need to execute this script from the reopository root. The script should 
# be in the 'scripts' directory.
# We use `cd folder && pwd` to enter the directory and print its absolute path.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$ROOT_DIR"

# This is mandatory software
cmake --version
git --version

# Parse arguments to trigger the following behaviours:
# 1. build EPANET on its own too [--build-epanet flag]
# 2. use the quiet EPANET variant [--quiet flag]
BUILD_EPANET=false
QUIET_EPANET=false
while [[ $# -gt 0 ]]; do
    case "$1" in
        --build-epanet)
            BUILD_EPANET=true
            shift
            ;;
        --quiet)
            QUIET_EPANET=true
            shift
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

# ----------------------------
# EPANET setup start

git submodule init
git submodule update
cd "$ROOT_DIR/bemelib/extern/EPANET"

configure_EPANET() {
    local directory=$1
    local git_target=$2
    # Forward extra arg to the build system
    local cmake_policy_arg="${3:-}"

    if [ "$QUIET_EPANET" = true ]; then
        directory+="-quiet"
        git_target+="-quiet"

        # if my remote has not been added yet, add it (necessary for the branches)
        if ! git remote | grep -q '^worktree-src$'; then
            git remote add --tags worktree-src git@github.com:zannads/EPANET.git
        fi

        git fetch worktree-src --tags

        if [ -d "$directory" ]; then
            git worktree remove --force "$directory"
        fi

        git worktree add --detach --force "$directory" "$git_target"
    fi

    if [ "$BUILD_EPANET" = true ]; then
        cmake -B "$directory/build" -S "$directory" \
            "-DCMAKE_BUILD_TYPE:STRING=Release" \
            $cmake_policy_arg
        cmake --build "$directory/build" --config Release
    fi
}

configure_EPANET "../EPANET" "beme-EN_v26.02.19"

# EPANET setup completed.
# ----------------------------

# ----------------------------
# BeMe setup start

cd "$ROOT_DIR"

# Function to build bemelib with CMake (with my naming convention)
build_beme_cmake() {
    local version=$1
    local directory="./bemelib/builds/releases/${version}"

    # Set extra argument if reproducibility mode is enabled
    local extra_args=()
    if [ "$QUIET_EPANET" = true ]; then
        extra_args="-DBEME_EPANET_QUIET=ON"
        directory+="-quiet"
    fi

    # Clean out the folder before building (if exists)
    if [ -d "$directory" ]; then
        rm -r "$directory"
    fi

    # Configure and build the projet
    cmake -B "$directory" -S ./bemelib \
        "-DCMAKE_BUILD_TYPE:STRING=Release" \
        "${extra_args[@]}"
    cmake --build "$directory" --config Release
}

# Actually build the default (latest) version of bemelib
build_beme_cmake "latest"

# BeMe setup completed.
# ----------------------------

exit 0