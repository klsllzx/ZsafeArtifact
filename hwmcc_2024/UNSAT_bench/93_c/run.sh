#!/bin/sh

party="$1"
design="$2"
property="$3"

/home/ubuntu/zkaig/build/aag_parser "$party" 8887 127.0.0.1 "$design" "$property"