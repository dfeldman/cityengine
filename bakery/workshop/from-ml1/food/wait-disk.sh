#!/bin/bash
# the redo run paused at 3.1 GB free (24 Dec 16:46 UTC): goes on by itself once 5.5 GB are free, tries for 3 hours, then gives up. Stop it: touch /scratch/bh/food/no-more
cd /scratch/bh/food; for i in $(seq 180); do [ -e no-more ] && exit; [ $(df --output=avail -B1 /scratch | tail -1) -gt 5500000000 ] && exec bash chain.sh; sleep 60; done; echo "GAVE UP, disk still full $(date)" >> chain.txt
