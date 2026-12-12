#!/bin/sh
# Rebuild every design listed in MANIFEST.tsv with pg_trace.c and compare it, byte for byte,
# with the copy in designs/. Needs a C compiler, tar and gzip. Takes a few minutes on one core.
set -eu
cd "$(dirname "$0")"
cc -O3 -o pg_trace pg_trace.c

# pg_trace reads small starting coverings from two folders inside its "kit" folder:
#   kit/archive_designs  the La Jolla Covering Repository archive designs (CC-BY-4.0, see README)
#   kit/published        the 79 designs in ../designs from this repository's first release
rm -rf kit regenerated
mkdir kit regenerated
tar -xzf ljcr-archive-designs.tar.gz -C kit
cp -R ../designs kit/published

same=0
different=0
tab=$(printf '\t')
while IFS="$tab" read -r name args; do
  # $args is left unquoted on purpose: it is the list of pg_trace arguments.
  ./pg_trace kit $args > "regenerated/$name"
  if gzip -dc "designs/$name.gz" | cmp -s - "regenerated/$name"; then
    same=$((same + 1))
  else
    different=$((different + 1))
    echo "DIFFERENT: $name"
  fi
done < MANIFEST.tsv
echo "$same designs regenerated identically, $different different"
[ "$different" -eq 0 ]
