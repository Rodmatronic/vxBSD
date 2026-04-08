#!/bin/bash
# Prepare include/version.h

VFILE="include/version.h"
OSNAME="vxBSD"
VERSION="0.01"
BTEMP=".builds"

if [ ! -f "$BTEMP" ]; then
    echo 0 > "$BTEMP"
fi

BUILDS=$(<"$BTEMP")

echo "#include <config.h>" > $VFILE
echo "#define KERN_OSTYPE \"$OSNAME\"" >> $VFILE
echo "#define KERN_OSRELEASE \"$VERSION\"" >> $VFILE

echo "#ifdef DEBUG" >> $VFILE
echo "  #define KERN_VERSION KERN_OSTYPE \" (DEBUG) \" KERN_OSRELEASE \" #$BUILDS: $(date) $LOGNAME@$(hostname):$(pwd)\""  >> $VFILE
echo "#else" >> $VFILE
echo "  #define KERN_VERSION KERN_OSTYPE \" \" KERN_OSRELEASE \" #$BUILDS: $(date) $LOGNAME@$(hostname):$(pwd)\""  >> $VFILE
echo "#endif" >> $VFILE

BUILDS=$((BUILDS + 1))
echo "$BUILDS" > "$BTEMP"
