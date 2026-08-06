#!/bin/bash
# Large benchmarks: > 500k clauses (9 benchmarks)
# Includes: ILA_Piccolo_{BEQ,BGEU,JALR,SRLI}_sanity, cal182, a10-p{23,35,41,53}

port=8887
ip="127.0.0.1"

while IFS= read -r protocol; do
  [[ -z "$protocol" ]] && continue

  design_file=$(echo "$protocol" | awk '{print $1}')
  property_file=$(echo "$protocol" | awk '{print $2}')

  echo "Starting protocol: design=$design_file, property=$property_file"

  log1="party1.log"
  log2="party2.log"

  build/aag_parser 1 $port $ip "$design_file" "$property_file" 2>&1 | tee -a "$log1" &
  pid1=$!

  build/aag_parser 2 $port $ip "$design_file" "$property_file" 2>&1 | tee -a "$log2" &
  pid2=$!

  wait $pid1 $pid2

  echo "Completed protocol: design=$design_file, property=$property_file"
done < protocols_large.txt
