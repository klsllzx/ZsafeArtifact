#!/bin/bash

port=8887
ip="127.0.0.1"

# Read protocols from protocols.txt
while IFS= read -r protocol; do
  # Skip empty lines
  [[ -z "$protocol" ]] && continue

  # Split the line into design and property file variables
  design_file=$(echo "$protocol" | awk '{print $1}')
  property_file=$(echo "$protocol" | awk '{print $2}')

  echo "Starting protocol: design=$design_file, property=$property_file"

  # Define log file names (adjust as needed)
  log1="party1.log"
  log2="party2.log"

  # Launch party 1 with a 1-hour timeout
  build/aag_parser 1 $port $ip "$design_file" "$property_file" 2>&1 | tee -a "$log1" &
  pid1=$!

  # Launch party 2 with a 1-hour timeout
  build/aag_parser 2 $port $ip "$design_file" "$property_file" 2>&1 | tee -a "$log2" &
  pid2=$!

  # Wait for both processes to complete (or timeout will kill them)
  wait $pid1 $pid2

  echo "Completed protocol: design=$design_file, property=$property_file"
done < protocols_finish.txt
