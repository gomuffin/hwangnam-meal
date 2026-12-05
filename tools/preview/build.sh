#!/bin/bash
# 사용: [EXTRA=-DBOARD_SQUARE4] tools/preview/build.sh <LovyanGFX 경로> <출력 폴더>
set -e
LGFX=${1:-../lgfx}
OUT=${2:-preview_out}
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$OUT" /tmp/lgfx_obj
SRCS=$(ls $LGFX/src/lgfx/v1/*.cpp $LGFX/src/lgfx/v1/misc/*.cpp $LGFX/src/lgfx/v1/panel/Panel_Device.cpp \
          $LGFX/src/lgfx/v1/panel/Panel_FrameBufferBase.cpp $LGFX/src/lgfx/v1/platforms/sdl/*.cpp)
CSRCS=$(ls $LGFX/src/lgfx/utility/*.c $LGFX/src/lgfx/Fonts/efont/*.c $LGFX/src/lgfx/Fonts/IPA/*.c)
OBJS=""
for f in $SRCS $CSRCS; do
  o=/tmp/lgfx_obj/$(echo $f | md5sum | cut -c1-10).o
  if [ ! -f $o ]; then
    case $f in *.c) gcc -O2 -DLGFX_SDL -I$LGFX/src $(pkg-config --cflags sdl2) -c $f -o $o ;;
                *) g++ -O2 -std=c++17 -DLGFX_SDL -I$LGFX/src $(pkg-config --cflags sdl2) -c $f -o $o ;; esac
  fi
  OBJS="$OBJS $o"
done
g++ -O2 -std=c++17 -Wall -Wno-unused-function $EXTRA -DLGFX_SDL -I$LGFX/src $(pkg-config --cflags sdl2) \
  "$HERE/preview.cpp" $OBJS $(pkg-config --libs sdl2) -lpthread -o /tmp/meal_preview
/tmp/meal_preview "$OUT"
