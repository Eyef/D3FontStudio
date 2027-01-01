#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 D3 Font Studio authors
#
# This file is part of D3 Font Studio, free software under the GNU General
# Public License, version 3 or any later version. See LICENSE for details.
#
# Cross-build (or MSYS2 build) with MinGW-w64. Produces static 32-bit executables in ./bin.
set -e
cd "$(dirname "$0")"
CROSS=${CROSS-i686-w64-mingw32-}
FT=third_party/freetype-2.15.0
OUT=build; rm -rf $OUT/ft; mkdir -p $OUT/ft bin
for f in base/ftsystem base/ftinit base/ftdebug base/ftbase base/ftbbox base/ftglyph base/ftbitmap base/ftsynth base/ftstroke \
         base/ftmm base/ftpfr base/ftwinfnt base/fttype1 autofit/autofit truetype/truetype type1/type1 cff/cff cid/type1cid \
         pfr/pfr type42/type42 winfonts/winfnt pcf/pcf bdf/bdf raster/raster smooth/smooth sfnt/sfnt psaux/psaux \
         psnames/psnames pshinter/pshinter gzip/ftgzip lzw/ftlzw sdf/sdf svg/svg hvf/hvf; do
  ${CROSS}gcc -c -O2 -w -DFT2_BUILD_LIBRARY -I$FT/include $FT/src/$f.c -o $OUT/ft/$(basename $f).o
done
rm -f $OUT/libfreetype.a; ${CROSS}ar rcs $OUT/libfreetype.a $OUT/ft/*.o

CXX="${CROSS}g++"
FLAGS="-std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -I$FT/include -DUNICODE -D_UNICODE"
CORE="src/core/files.cpp src/core/fontcore.cpp src/core/metrics.cpp src/core/output.cpp"
$CXX $FLAGS -static -s $CORE src/cli/main.cpp $OUT/libfreetype.a -lshell32 -o bin/ExportUnicodeFontToDoom3.exe
if [ -f src/gui/main.cpp ]; then
  ${CROSS}windres src/gui/app.rc -I src/gui -O coff -o $OUT/app.res
  $CXX $FLAGS -static -s -mwindows -municode $CORE src/gui/*.cpp $OUT/app.res $OUT/libfreetype.a \
      -lcomctl32 -lcomdlg32 -lshell32 -lole32 -lgdi32 -luuid -o bin/D3FontStudio.exe
fi
ls -l bin
