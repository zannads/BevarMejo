#!/bin/zsh

# Don't exit on command failures - we handle them manually
set +e

# Set bevarmejo_dir to the first argument if provided, otherwise use default
if [[ $# -gt 0 ]]; then
    bevarmejo_dir="$1"
else
    bevarmejo_dir="$HOME/repos/BevarMejo"
fi

# Start working on the test directory
cd $HOME/data/.bevarmejo-test

# Define version ranges and their corresponding experiment ranges (start:end)
declare -A version_experiments=(
    ["24.4.0"]="7:9"
    ["24.6.0"]="10:15"
    ["24.10.99"]="16:17"
    ["24.11.99"]="18:19"
    ["25.1.99"]="20:25"
    ["25.11.99"]="26:44"
)

# Define the two error cases - version:experiment:variation:expected_exit_code
error_cases=(
    "24.4.0:10:1:134"  # Applying a future version
    "24.6.0:9:2:134"   # Applying a deprecated version
)

# Create log directory if it doesn't exist
if [[ ! -d "$HOME/var" ]]; then
    mkdir "$HOME/var"
fi
if [[ ! -d "$HOME/var/log" ]]; then
    mkdir "$HOME/var/log"
fi

success=true
successful_tests=0
total_tests=0

# Function to run a single test
run_test() {
    local version=$1
    local experiment=$2
    local variation=$3
    local expected_result=$4
    
    local version_dir=$bevarmejo_dir/releases/$version
    local bemesim=$version_dir/cli/beme-sim
    local bemedata=$HOME/data/.bevarmejo-test/experiments
    local filename=$(printf "bemesim__%03d-%d" $experiment $variation)
    
    # Debug output
    echo "  Testing: $filename.json"
    
    local output_file="$HOME/var/log/output_${version}_${filename}.log"
    echo "    Running command..."
    $bemesim $bemedata/$filename.json > $output_file 2>&1
    local result=$?

    # echo "    Exit code: $result (expected: $expected_result)"
    
    if [[ $result -eq $expected_result ]]; then
        echo "    ✓ SUCCESS"
        ((successful_tests++))
        # Remove the output file if the execution was successful
        rm "$output_file"
        return 0
    else
        echo "    Executable: $bemesim"
        echo "    Data file: $bemedata/$filename.json"
        echo "    ✗ FAILED: expected $expected_result, got $result"
        echo "    Check log: $output_file"
        success=false
        return 1
    fi
}

# Function to check if a test should return an error
should_return_error() {
    local version=$1
    local experiment=$2
    local variation=$3
    
    for error_case in "${error_cases[@]}"; do
        IFS=":" read -r err_version err_experiment err_variation err_code <<< "$error_case"
        if [[ "$version" == "$err_version" && "$experiment" == "$err_experiment" && "$variation" == "$err_variation" ]]; then
            echo $err_code
            return 0
        fi
    done
    echo 0  # Default success code
    return 1
}

echo "Starting BevarMejo test suite..."
echo "Testing error cases and version compatibility..."
echo

# Run tests for each version
for version in "${(@k)version_experiments}"; do
    experiment_range=${version_experiments[$version]}
    IFS=":" read -r start_exp end_exp <<< "$experiment_range"
    echo "Testing version $version (experiments $start_exp-$end_exp)..."
    
    for ((experiment=start_exp; experiment<=end_exp; experiment++)); do
        for variation in 1 2; do
            expected_result=$(should_return_error $version $experiment $variation)
            run_test $version $experiment $variation $expected_result

            # Increment counters
            ((total_tests++))
        done
    done
    echo
done

# Final results
echo "========================================="
if [[ $success == true ]]; then
    echo "🎉 All tests completed successfully!"
    echo "Total tests passed: $successful_tests/$total_tests"
    exit 0
else
    echo "❌ Some tests failed."
    echo "Success rate: $successful_tests/$total_tests"
    echo "Please check the logs for more information."
    exit 1
fi