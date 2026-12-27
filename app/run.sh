#!/bin/sh
# Tapped in the Mode menu. MPC keeps running: the app only draws over it, through Plugin Manager 3.0's display add-in.
D=$(cd "$(dirname "$0")" && pwd)
A=armv7; [ "$(uname -m)" = aarch64 ] && A=aarch64
B=/data/bpm-samples.bin                                   # copy: removable drives are noexec
cp "$D/bin/$A/bpm-samples" $B.new && chmod 755 $B.new && mv $B.new $B || exit 1
unset LD_PRELOAD
setsid $B >/tmp/bpm-samples.log 2>&1 </dev/null &
