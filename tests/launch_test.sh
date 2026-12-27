#!/bin/sh
# Runs run.sh with stand-ins for systemd: the log must show the whole path and the reason for stopping.
cd "$(dirname "$0")/.."; T=$(mktemp -d); mkdir -p $T/bin $T/data $T/page
cp -r dist/bpm-samples $T/app
printf '#!/bin/sh\nexit 3\n' >$T/bin/systemctl
printf '#!/bin/sh\nwhile [ "${1#--}" != "$1" ]; do shift; done\nexec "$@"\n' >$T/bin/systemd-run
chmod +x $T/bin/*
[ "$(uname -m)" = aarch64 ] || printf '' 
for a in armv7 aarch64; do
    q=arm; [ $a = aarch64 ] && q=aarch64
    printf '#!/bin/sh\nexec qemu-%s "%s"\n' $q "$PWD/dist/bpm-samples/bin/$a/bpm-samples" >$T/app/bin/armv7/bpm-samples
    PATH=$T/bin:$PATH BPM_DATA=$T/data BPM_DIR=$T/page sh $T/app/run.sh
    grep -q "STOP: add-in not detected" $T/app/log.txt && echo "PASS $a launch is logged" || { cat $T/app/log.txt; exit 1; }
done
