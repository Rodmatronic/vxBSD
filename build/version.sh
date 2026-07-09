#!/bin/bash
# Prepare include/version.h

VFILE="include/version.h"
OSNAME="vxBSD"
VERSION="0.0.6"
BTEMP=".builds"

if [ ! -f "$BTEMP" ]; then
    echo 0 > "$BTEMP"
fi

BUILDS=$(<"$BTEMP")

echo "#include <config/config.h>" > $VFILE
echo "#define KERN_OSTYPE \"$OSNAME\"" >> $VFILE
echo "#define KERN_OSRELEASE \"$VERSION\"" >> $VFILE

echo "#ifdef DIAGNOSTIC" >> $VFILE
echo "  #define KERN_VERSION KERN_OSTYPE \" (DIAG) \" KERN_OSRELEASE \" #$BUILDS: $(date)\""  >> $VFILE
echo "#else" >> $VFILE
echo "  #define KERN_VERSION KERN_OSTYPE \" \" KERN_OSRELEASE \" #$BUILDS: $(date)\""  >> $VFILE
echo "#endif" >> $VFILE

BUILDS=$((BUILDS + 1))
echo "$BUILDS" > "$BTEMP"
