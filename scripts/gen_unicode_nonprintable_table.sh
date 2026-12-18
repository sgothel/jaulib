#! /bin/sh

set -x

sdir=`dirname $(readlink -f $0)`
rootdir=`dirname $sdir`
bname=`basename $0 .sh`

# Fetch a pinned UCD version (never 'latest' for reproducible builds)
UCD_VERSION=16.0.0

TOOL=gen_unicode_nonprintable_table
TOOLSRC=${rootdir}/build_tools/${TOOL}.cpp

DO_DOWNLOAD=0

if [ ${DO_DOWNLOAD} -ne 0 ] ; then
    mkdir -p ${rootdir}/resources/ucd/extracted
    curl -o ${rootdir}/resources/ucd/extracted/DerivedGeneralCategory.txt \
         https://www.unicode.org/Public/${UCD_VERSION}/ucd/extracted/DerivedGeneralCategory.txt
    curl -o ${rootdir}/resources/ucd/DerivedCoreProperties.txt \
         https://www.unicode.org/Public/${UCD_VERSION}/ucd/DerivedCoreProperties.txt
fi

g++ -std=c++23 -O2 -o ${TOOL} ${TOOLSRC}
./${TOOL} ${rootdir}/resources/ucd > ucd_not_printable_ranges.${UCD_VERSION}.inc

