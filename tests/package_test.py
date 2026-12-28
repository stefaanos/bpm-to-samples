"""The release zip: LF line endings, executable scripts and binaries, launcher layout."""
import json, sys, zipfile
z = zipfile.ZipFile(sys.argv[1]); info = {i.filename: i for i in z.infolist()}
top = "bpm-samples/"
for f in ("run.sh", "uninstall.sh", "bin/armv7/bpm-samples", "bin/aarch64/bpm-samples"):
    assert (info[top + f].external_attr >> 16) & 0o111 == 0o111, f + " is not executable"
assert top + "LICENSE" in info and top + "LICENSE.openmpc" in info, "licence missing"
for f in ("run.sh", "uninstall.sh", "launcher.json"):
    assert b"\r" not in z.read(top + f), f + " has CRLF line endings"
m = json.loads(z.read(top + "launcher.json"))
assert top + m["file32"] in info and top + m["file64"] in info and top + "button.png" in info
print("PASS package: LF, executable bits, launcher layout")
