#!/usr/bin/env bash
myself=`realpath -s "$0"`
myPath=`dirname "$myself"`
cd "$myPath/"
docDstPath=../../../mux-doc-gen/doxygen/mux
if [ ! -d "$docDstPath" ]; then mkdir -p "$docDstPath"; fi
doxygen mul_doxygen.conf

echo ""
echo "docs generated under:"
realpath -s "$docDstPath"
echo ""

# todo: docs from markdown files.
