#!/bin/bash
# Builds bin/monsound.sys, the small sound driver. Needs fasm and the KolibriOS source:
#   bash sound/build.sh ~/kolibrios
cd "$(dirname "$0")"; [ -f "$1/drivers/peimport.inc" ] || { echo "Tell me where the KolibriOS source is"; exit 1; }
INCLUDE="$1/drivers" fasm monsound.asm ../bin/monsound.sys
