#!/bin/sh
# Static musl binaries for both CPUs. Needs: pip install ziglang pillow
set -eu
cd "$(dirname "$0")"
V=$(cat VERSION)
rm -rf dist; A=dist/bpm-samples; mkdir -p $A/bin/armv7 $A/bin/aarch64
CC="python3 -m ziglang cc -std=gnu11 -O2 -static -s -Wall -Wno-deprecated-non-prototype -Isrc src/app.c"
$CC -target arm-linux-musleabihf -mcpu=cortex_a17 -o $A/bin/armv7/bpm-samples
$CC -target aarch64-linux-musl -o $A/bin/aarch64/bpm-samples
cp app/launcher.json app/run.sh app/uninstall.sh src/LICENSE.openmpc $A/
cp LICENSE $A/LICENSE
chmod 755 $A/*.sh $A/bin/*/bpm-samples
python3 - <<'P'
from PIL import Image, ImageDraw
im = Image.new("RGBA", (128, 128)); d = ImageDraw.Draw(im)
d.rounded_rectangle((0, 0, 127, 127), 28, fill="#1c1f24")
d.line([(20,70),(36,70),(46,36),(58,100),(70,28),(82,88),(90,60),(108,60)], fill="#ff6b2b", width=8, joint="curve")
import os
if os.path.exists("icon.png"): im = Image.open("icon.png").convert("RGBA").resize((128, 128), Image.LANCZOS)
im.save("dist/bpm-samples/button.png")
P
(cd dist && python3 -m zipfile -c bpm-samples-$V-mpc.zip bpm-samples/)
python3 tools/catalog_entry.py dist/bpm-samples-$V-mpc.zip "$V"
