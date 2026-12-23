#!/bin/bash
# extract.sh CITY(paris|sf) — the places OpenStreetMap maps as areas, for land-bake: l.jsonl to ml1:/scratch/ce/land/CITY. Paris also: python3 -I tools/land/irc.py in a work folder, then rsync irc/ there.
c=$1; W=${TMPDIR:-/tmp}/land-$c; mkdir -p $W; cd $W || exit 1; O=/Users/dfeldman/cityengine/tools/cache/osm
[ $c = sf ] && { B=-122.53,37.70,-122.32,37.88; F=norcal-latest; } || { B=2.05,48.77,2.49,48.95; F=ile-de-france-latest; }
nice osmium extract -b $B $O/$F.osm.pbf -o p.pbf --overwrite && nice osmium tags-filter p.pbf a/landuse a/amenity a/leisure a/natural a/railway a/man_made a/industrial a/power a/tourism a/place a/highway=pedestrian,construction,service,platform a/public_transport a/military a/aeroway a/surface a/landcover a/barrier=hedge -o l.pbf --overwrite && nice osmium export l.pbf --geometry-types=polygon -f geojsonseq -x print_record_separator=false -o l.jsonl --overwrite && rsync -a l.jsonl ml1.internal:/scratch/ce/land/$c/
