#!/bin/bash
# Feeds damaged data to what reads files that come from outside. Needs Clang of MSYS2 (UCRT64), Python and the Windows SDK.
# bash tests/fuzz/run.sh [seconds] [seed]        Whatever crashes is left in build/fuzz/<target>.crash
# Undefined behaviour stops the program at once, and every allocation lies against a page that cannot be touched (guard.c).
cd "$(dirname "$0")/../.."; here=tests/fuzz; to=build/fuzz; mkdir -p $to/o $to/inc/winsqlite
sdk=$(ls -d "/c/Program Files (x86)/Windows Kits/10/Include/"10.0.2* | tail -1); lib="${sdk/Include/Lib}/um/x64"
cp "$sdk/um/winsqlite/winsqlite3.h" $to/inc/winsqlite/; cp "$sdk/um/icu.h" "$lib/winsqlite3.lib" "$lib/icu.lib" $to/inc/
flags="-std=c17 -g -O1 -fsanitize=undefined,float-cast-overflow -fsanitize-trap=all -Icore -I$here -idirafter $to/inc -D_CRT_SECURE_NO_WARNINGS -Wno-deprecated-declarations -DOM_VERSION=\"0\""
targets=$(cd $here; ls *.c | grep -v "driver\|guard" | sed 's/\.c//')
{ ls core/*.c; for t in $targets; do echo $here/$t.c; done; } | xargs -P 6 -I{} sh -c "clang $(printf '%q ' $flags) -fsanitize-coverage=trace-pc -include guard.h -c {} -o $to/o/\$(basename \$(dirname {}))-\$(basename {} .c).o" || exit 1
clang -std=gnu17 -O2 -Wall -c $here/driver.c -o $to/driver.o && clang -O2 -c $here/guard.c -o $to/guard.o || exit 1
python $here/samples.py $to || exit 1
bad=0
for t in $targets; do clang $([ $t = map ] && echo -Wl,--wrap=om_package_tile,--wrap=om_read_file) $to/o/fuzz-$t.o $to/o/core-*.o $to/driver.o $to/guard.o $to/inc/winsqlite3.lib $to/inc/icu.lib -lbcrypt -o $to/$t.exe 2> >(grep -v drectve) || exit 1; done
for t in $targets; do ( $to/$t.exe $to/samples-$t ${1:-30} ${2:-1} $to/$t.now > $to/$t.log 2>&1; echo $? > $to/$t.exit ) & done; wait
for t in $targets; do
    echo "$t: $(cat $to/$t.log)"
    if [ "$(cat $to/$t.exit)" != 0 ]; then bad=1; python -c "import struct,sys; d=open(sys.argv[1],'rb').read(); n,=struct.unpack('<I',d[:4]); open(sys.argv[2],'wb').write(d[4:4+n])" $to/$t.now $to/$t.crash; echo "   CRASHED ($(cat $to/$t.exit)): $to/$t.crash"; fi
done
exit $bad
