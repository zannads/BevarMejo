#!/bin/bash

hyperfine --metrics=default \
    --warmup 1 \
    --runs 3 \
    -L version 26.12.2,26.12.3 \
    -L variant arm64,arm64-quiet \
    -L test 1,2,3 \
    --export-json hyperfine-T1_T3.json \
    './releases/beme-{version}-macos-{variant}/bin/beme-opt ./data/test/fixtures/performance/bemeopt__T{test}.json'

hyperfine --metrics=default \
    --warmup 0 \
    --runs 5 \
    -L test 1,2,3,4 \
    --export-json hyperfine-T1_T4_.json \
    --prepare 'cp ./data/test/fixtures/performance/bemeopt__T{test}.json ./data/test/fixtures/performance/c7ba36c/bemeopt__T{test}-c7ba36c-${HYPERFINE_ITERATION}.json' \
    -S './bemelib/builds/VSCode/Release/cli/beme-opt ./data/test/fixtures/performance/c7ba36c/bemeopt__T{test}-c7ba36c-${HYPERFINE_ITERATION}.json'