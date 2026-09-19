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
            BRANCH="dev/main"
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
        --latest-quiet)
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

if [ $BUILD_EPANET ]; then
    cmake -B "./build" -S .
    cmake --build "./build"
fi

if [ "$REPRODUCIBILITY" = true ] || [ "$QUIET_EPANET" = true ]; then
    # If reproducibility mode on, prepare also the other worktrees
    echo "Reproducibility/quiet mode enabled. Preparing various EPANET versions on their own worktrees."

    # if my remote has not been added yet, add it (necessary for the branches)
    if ! git remote | grep -q '^worktree-src$'; then
        git remote add --tags worktree-src git@github.com:zannads/EPANET.git
    fi

    git fetch worktree-src --tags

    mkdir -p ../EPANET.beme

    # Function to create the EPANET worktrees with my naming convention
    create_EPANET_worktree() {
        local version=$1
        local directory="../EPANET.beme/${version}"
        
        # Forward extra arg to the build system
        local cmake_policy_arg="${2:-}"

        if [ -d "$directory" ]; then
            git worktree remove --force "$directory"
        fi
        
        if [ "$version" = "quiet" ]; then
            local git_target="beme/en-quiet"

            git worktree add --force "$directory" "$git_target"
        else
            local git_target="beme/en-v${version}" # <- targets the branch when we need
            # the "quiet" version of the old version. If we use the tag, we get
            # the original EPANET at that version:
            # local git_target="beme-EN_v${version}"

            git worktree add --detach --force "$directory" "$git_target"
        fi

        if [ $BUILD_EPANET ]; then
            cmake -B "$directory/build" -S "$directory" \
                "-DCMAKE_BUILD_TYPE:STRING=Release" \
                $cmake_policy_arg
            cmake --build "$directory/build" --config Release
        fi
    }

    # Actually checkout the worktrees
    if [ "$REPRODUCIBILITY" = true ]; then
        create_EPANET_worktree "25.9.30"
        create_EPANET_worktree "24.12.21" "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
        create_EPANET_worktree "24.6.18" "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
    fi

    if [ "$QUIET_EPANET" = true ]; then
        create_EPANET_worktree "quiet"
    fi
fi

# EPANET setup completed.
# ----------------------------

cd ../../../ # Move back to main folder

# Function to build bemelib with CMake (with my naming convention)
build_beme_cmake() {
    local version=$1
    local directory="./releases/${version}"

    # Clean out the folder before building (if exists)
    if [ -d "$directory" ]; then
        rm -r "$directory"
    fi

    # Set extra argument if reproducibility mode is enabled
    local extra_args=()
    if [ "$version" = "latest" ] && [ "$QUIET_EPANET" = true ]; then
        extra_args="-DUSE_BEME_EPANET_FORK=ON"
    fi

    # Configure and build the projet
    cmake -B "$directory" -S ./bemelib \
        "-DPROJECT_VERSION:STRING=${version}" \
        "-DCMAKE_BUILD_TYPE:STRING=Release" \
        "${extra_args[@]}"
    cmake --build "$directory" --config Release
}

# Actually build the default (latest) version of bemelib
build_beme_cmake "latest"

# If reproducibility mode on, build also the other versions
if [ "$REPRODUCIBILITY" = true ]; then
    versions=("24.4.0" "24.6.0" "24.10.99" "24.11.99" "25.1.99" "25.11.99")
    for ver in "${versions[@]}"; do
        build_beme_cmake "$ver"
    done
fi

exit 0