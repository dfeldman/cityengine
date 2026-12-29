# sleepuntil.sh FILE N : at most 170 s, until the file has N lines
for i in {1..34}; do [ $(wc -l < $1) -ge $2 ] && break; sleep 5; done; cut -c1-52 $1
