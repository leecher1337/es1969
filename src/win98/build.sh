#!/bin/bash
# Build ES1969.sys for Windows 98 SE (x86 WDM, PortCls) from src/win2k with msvc-wine
# (github.com/mstorsjo/msvc-wine) and the headers of the NuGet WDK, on Linux.
#
#   MSVC=<msvc-wine install dir> WDK=<NuGet WDK Include/<version> dir> src/win98/build.sh [OUT]
#
# The x86 WDK has no kernel libraries any more: the import libraries for NTKERN
# (ntoskrnl.exe, hal.dll) and portcls.sys are made from the .def files here with
# llvm-dlltool, and CUnknown (stdunk.lib) is compiled from stdunk.cpp.
# Win98's NTKERN maps the file as it is on disk: it is linked like Win98's own WDM
# drivers (SectionAlignment = FileAlignment = 16, base 0x10000), or it jumps into the
# wrong bytes.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$HERE/../win2k
OUT=$(mkdir -p "${1:-$HERE/build}" && cd "${1:-$HERE/build}" && pwd)
: "${MSVC:?set MSVC to the msvc-wine install directory}"
: "${WDK:?set WDK to the WDK Include/<version> directory}"
DLLTOOL=${DLLTOOL:-llvm-dlltool}
BIN=$MSVC/bin/x86
SDKS=$(ls -d "$MSVC"/kits/10/include/*/shared | tail -1)
VCI=$(ls -d "$MSVC"/vc/tools/msvc/*/include | tail -1)
export WINEDEBUG=${WINEDEBUG:--all}
w() { echo "z:${1//\//\\}"; }

INC="/I$(w "$HERE") /I$(w "$SRC") /I$(w "$WDK/km/crt") /I$(w "$WDK/km") /I$(w "$WDK/shared") /I$(w "$SDKS") /I$(w "$VCI")"
# Windows 2000 interfaces (WDM 1.0 as far as Windows 98 SE has it), no checked-build asserts
DEFS="/DES1969_WIN98 /D_WIN32 /DUNICODE /D_UNICODE /DLOAD_PATCHES /D_X86_=1 /Di386=1 /DSTD_CALL
      /DCONDITION_HANDLING=1 /DNTDDI_VERSION=0x06010000 /D_WIN32_WINNT=0x0601 /DWINVER=0x0601
      /DWIN9X_COMPAT_SPINLOCK /DNDEBUG /DDEPRECATE_DDK_FUNCTIONS=1 /DPOOL_NX_OPTOUT=1"
# No /GS (no security cookie import), no SSE (Windows 98 does not save the FPU/SSE state
# in kernel mode), stdcall
CFLAGS="/nologo /c /kernel /X /W3 /O2 /Oi /Gy /GS- /GR- /EHs-c- /Zp8 /Gz /Zi /Fdes1969.pdb
        /arch:IA32 /wd4996 /wd4595 /wd4005"

cd "$OUT"
for f in adapter common minfm mintopo minuart minwave NATV; do
    "$BIN/cl" $CFLAGS $INC $DEFS "$(w "$SRC/$f.cpp")" /Fo$f.obj
done
for f in cfg98 irq98 stdunk; do
    "$BIN/cl" $CFLAGS $INC $DEFS "$(w "$HERE/$f.cpp")" /Fo$f.obj
done
"$BIN/cl" $CFLAGS $INC $DEFS "$(w "$HERE/crt98.c")" /Focrt98.obj
for d in ntoskrnl hal portcls; do
    # -k: the symbols keep @N, the imported names lose it (as NTKERN exports them)
    "$DLLTOOL" -m i386 -k -d "$HERE/$d.def" -l $d.lib
done
"$BIN/rc" /nologo /i "$(w "$WDK/shared")" /i "$(w "$SDKS")" /i "$(w "$WDK/km")" /i "$(w "$SRC")" \
    /fo es1969.res "$(w "$SRC/es1969.rc")"
"$BIN/link" /nologo /DRIVER /SUBSYSTEM:NATIVE,5.01 /OSVERSION:4.10 /ENTRY:DriverEntry@8 \
    /NODEFAULTLIB /MACHINE:X86 /SAFESEH:NO /BASE:0x10000 /ALIGN:16 /FILEALIGN:16 \
    /RELEASE /DEBUG /OPT:REF /OPT:ICF /MERGE:_TEXT=.text /MERGE:_PAGE=PAGE \
    /OUT:es1969.sys /PDB:es1969sys.pdb /MAP:es1969.map \
    adapter.obj common.obj minfm.obj mintopo.obj minuart.obj minwave.obj NATV.obj \
    stdunk.obj crt98.obj cfg98.obj irq98.obj es1969.res ntoskrnl.lib hal.lib portcls.lib
cp "$HERE/es1969.inf" es1969.inf
ls -l es1969.sys es1969.inf
