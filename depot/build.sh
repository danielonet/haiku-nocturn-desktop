#!/bin/sh
# Builds an unmodified HaikuDepot on a Haiku machine, outside Haiku's Jam build,
# so the Nocturne changes can be made as small patches on top of it.
# Run it on Haiku, in this folder. It needs git, python3, make and g++ (the
# haiku_devel and gcc packages) and about 150 MB of disk space.

set -e
here=$(pwd)
work=$HOME/depot-build
mkdir -p "$work"
cd "$work"

if [ ! -d haiku ]; then
	git clone --depth 1 --filter=blob:none --sparse https://review.haiku-os.org/haiku haiku
fi
( cd haiku && git sparse-checkout set src/apps/haikudepot src/servers/package \
	src/kits/network/libnetservices src/kits/interface headers/os headers/private )

# HaikuDepot's JSON models and parsers are generated from the server's schemas
d=haiku/src/apps/haikudepot
for name in dumpexportrepository dumpexportpkg dumpexportreference; do
	mkdir -p gen/$name
	python3 $d/build/scripts/jsonschema2cppmodel.py \
		--jsonschemafile $d/server/schema/$name.json --outputdirectory gen/$name
	python3 $d/build/scripts/jsonschema2cppparser.py \
		--jsonschemafile $d/server/schema/$name.json --outputdirectory gen/$name
done

# The Nocturne changes: new files, and small patches on top of HaikuDepot's own files
cp "$here"/nocturne/*.cpp "$here"/nocturne/*.h $d/ui/
for patch in "$here"/nocturne/*.patch; do
	if ( cd haiku && git apply --check "$patch" 2>/dev/null ); then
		( cd haiku && git apply "$patch" )
	fi
done

cp "$here/Makefile" "$here/sources.txt" .
make -j2
rc -o HaikuDepot.rsrc $d/HaikuDepot.rdef
xres -o HaikuDepot HaikuDepot.rsrc
mimeset -f HaikuDepot
echo "Built $work/HaikuDepot"
