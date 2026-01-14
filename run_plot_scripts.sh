#!/bin/bash

# Script to run all Python plotting scripts with benchmark_results_party1.csv as input
# Updated to use plot_new/ directory with scripts that accept CSV as argument
# Usage: ./run_plot_scripts.sh [optional: csv_file_path]

INPUT_FILE="${1:-benchmark_results_party1.csv}"

# Check if input file exists
if [ ! -f "$INPUT_FILE" ]; then
    echo "Error: $INPUT_FILE not found!"
    exit 1
fi

echo "Running all plotting scripts with $INPUT_FILE..."
echo "================================================"

# Array of all Python scripts in plot_new directory
SCRIPTS=(
    "plot_new/btt.py"
    "plot_new/cheat.py"
    "plot_new/online_design_commit.py"
    "plot_new/invariant_property.py"
    "plot_new/basestep_final.py"
    "plot_new/bubble_final.py"
    "plot_new/compare.py"
)

# Track results
SUCCESS=0
FAILED=0

# Run each script
for script in "${SCRIPTS[@]}"; do
    if [ -f "$script" ]; then
        echo ""
        echo "Running: $script"
        echo "----------------------------------------"
        python3 "$script" "$INPUT_FILE"
        if [ $? -eq 0 ]; then
            echo "✓ $script completed successfully"
            ((SUCCESS++))
        else
            echo "✗ $script failed with exit code $?"
            ((FAILED++))
        fi
    else
        echo "✗ Warning: $script not found, skipping..."
        ((FAILED++))
    fi
done

echo ""
echo "================================================"
echo "Results: $SUCCESS succeeded, $FAILED failed"
echo "All plotting scripts completed!"
