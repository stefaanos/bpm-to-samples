#!/bin/sh
# Architecture check, then maths, touch and knob tests on the real binaries (Ubuntu: apt install qemu-user)
set -eu
cd "$(dirname "$0")"
fail=0
for t in "armv7 arm ELF32 ARM$" "aarch64 aarch64 ELF64 AArch64"; do
    set -- $t
    bin=dist/bpm-samples/bin/$1/bpm-samples
    readelf -h $bin | grep -q "Class:.*$3"; readelf -h $bin | grep -q "Machine:.*$4"
    echo "PASS $1 is $3"
    check() { name=$1; want=$2; shift 2
        got=$(qemu-$q $bin --test "$@")
        case " $got " in *" $want "*) echo "PASS $arch $name" ;; *) echo "FAIL $arch $name: $got"; fail=1 ;; esac; }
    q=$2; arch=$1
    check default "len=88200 exact=1 start=0 end=88200"
    check 48k "len=96000" tap:881,46
    check 96k "len=192000" tap:1011,46
    check preset90 "len=117600" tap:650,140
    check plus-minus "bpm10=1200" tap:515,140 tap:205,140
    check eighth "len=11025" tap:925,236
    check x32 "len=2822400" tap:1200,330
    check start-1000 "end=89200" tap:450,665 tap:485,284 tap:640,584 tap:640,584 tap:640,584 tap:756,694
    check keypad-133 "exact=0" tap:360,140 tap:485,284 tap:795,284 tap:795,284 tap:756,694
    check wheel "bpm10=1197" wheel:-3
    check exit "quit=1" tap:1200,46
    python3 tests/overlay_test.py qemu-$q $bin || fail=1
done
! grep -qE "systemctl (stop|restart|kill)" app/run.sh src/app.c && echo "PASS nothing stops MPC" || fail=1
sh tests/launch_test.sh || fail=1
python3 tests/package_test.py dist/bpm-samples-$(cat VERSION)-mpc.zip || fail=1
[ $fail = 0 ] && echo "ALL PASSED"
exit $fail
