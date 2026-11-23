#!/bin/bash
set -e

# This is mandatory software
cmake --version
git --version

# Parse arguments: two things can be done at this moment:
# 1. dev mode [--dev flag]
# 2. reproducibility mode (builds all previous releases) [--reproducibility flag]
BRANCH="master"
REPRODUCIBILITY=false
BUILD_EPANET=false
QUIET_EPANET=false
while [[ $# -gt 0 ]]; do
    case "$1" in
        --dev)
            BRANCH="dev/restarting"
            shift
            ;;
        --reproducibility)
            REPRODUCIBILITY=true
            shift
            ;;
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

cd .. # Move out of the scripts folder

git checkout $BRANCH

# Prepare the submodule and add my remote to have the extra branches
git submodule init
git submodule update
cd bemelib/extern/EPANET

# Function to build EPANET on a given directory
build_EPANET() {
    local directory=$1
    # Forward extra arg to the build system
    local cmake_policy_arg="${2:-}"

    if [ "$QUIET_EPANET" = true ]; then
        directory+="-quiet"
    fi

    if [ "$BUILD_EPANET" = true ]; then
        cmake -B "$directory/build" -S "$directory" \
            "-DCMAKE_BUILD_TYPE:STRING=Release" \
            $cmake_policy_arg
        cmake --build "$directory/build" --config Release
    fi
}

# Function to create the EPANET worktrees of a target in a given directory
create_EPANET_worktree() {
    local git_target=$1
    local directory=$2

    if [ "$QUIET_EPANET" = true ]; then
        git_target+="-quiet"
        directory+="-quiet"
    fi

    if [ -d "$directory" ]; then
        git worktree remove --force "$directory"
    fi

    git worktree add --detach --force "$directory" "$git_target"
}

if [ "$REPRODUCIBILITY" = true ]; then
    # If reproducibility mode on, prepare also the other worktrees
    echo "Reproducibility mode enabled. Preparing various EPANET versions on their own worktrees."

    # if my remote has not been added yet, add it (necessary for the branches)
    if ! git remote | grep -q '^worktree-src$'; then
        git remote add --tags worktree-src git@github.com:zannads/EPANET.git
    fi

    git fetch worktree-src --tags

    mkdir -p ../EPANET.beme

    # Actually checkout the worktrees
    create_EPANET_worktree "beme-EN_v24.6.18" "../EPANET.beme/24.6.18"
    build_EPANET "../EPANET.beme/24.6.18" "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
    create_EPANET_worktree "beme-EN_v24.12.21" "../EPANET.beme/24.12.21"
    build_EPANET "../EPANET.beme/24.12.21" "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
    create_EPANET_worktree "beme-EN_v25.9.30" "../EPANET.beme/25.9.30"
    build_EPANET "../EPANET.beme/25.9.30"
fi

# Actually build the latest based on the git submodule (let the function decide)
if [ "$QUIET_EPANET" = true ]; then
    create_EPANET_worktree "beme/en" "../EPANET"
fi
build_EPANET "../EPANET" 

# EPANET setup completed.
# ----------------------------

cd ../../../ # Move back to main folder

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
        "-DPROJECT_VERSION:STRING=${version}" \
        "-DCMAKE_BUILD_TYPE:STRING=Release" \
        "${extra_args[@]}"
    cmake --build "$directory" --config Release
}

# If reproducibility mode on, build also the other versions
if [ "$REPRODUCIBILITY" = true ]; then
    versions=("24.4.0" "24.6.0" "24.10.99" "24.11.99" "25.1.99" "25.11.99")
    for ver in "${versions[@]}"; do
        build_beme_cmake "$ver"
    done
fi

# Actually build the default (latest) version of bemelib
build_beme_cmake "latest"

exit 0