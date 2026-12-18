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
    --export-json ./data/test/fixtures/performance/87664c6/hyperfine-T1_T4-87664c6.json \
    --prepare 'cp ./data/test/fixtures/performance/bemeopt__T{test}.json ./data/test/fixtures/performance/87664c6/bemeopt__T{test}-87664c6-${HYPERFINE_ITERATION}.json' \
    -S './bemelib/builds/VSCode/Release/cli/beme-opt ./data/test/fixtures/performance/87664c6/bemeopt__T{test}-87664c6-${HYPERFINE_ITERATION}.json'