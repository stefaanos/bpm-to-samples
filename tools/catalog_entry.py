"""Checks the release zip as the Plugin Manager does and writes the catalog/device_apps.json entry for it."""
import hashlib, json, sys, zipfile
path, v = sys.argv[1], sys.argv[2]
names = zipfile.ZipFile(path).namelist()
assert all(n.startswith("bpm-samples/") and ".." not in n for n in names), "zip must hold exactly one folder"
assert {"bpm-samples/launcher.json", "bpm-samples/button.png"} <= set(names)
repo = "stefaanos/bpm-to-samples"
entry = {
  "id": "bpm-samples", "kind": "tool", "device": "mpc", "models": ["MPC One+"],
  "title": "BPM Samples",
  "summary": "BPM to sample length calculator shown over the MPC while your project keeps playing. Needs the Plugin Manager 3.0 app's display add-in.",
  "author": "Stefaan Adriansens", "license": "MIT", "repo": repo, "version": v,
  "release": f"https://github.com/{repo}/releases/tag/v{v}",
  "download": {"url": f"https://github.com/{repo}/releases/download/v{v}/bpm-samples-{v}-mpc.zip",
               "sha256": hashlib.sha256(open(path, "rb").read()).hexdigest()},
  "install": {"type": "launcher", "folder": "bpm-samples", "min_os": "3.11"},
  "uninstall": "Delete Launchers/bpm-samples (uninstall.sh removes /data/bpm-samples.bin).",
  "tested": [],
  "user_data": {"changes_stock_data": False, "writes_outside": [
      "/data/bpm-samples.bin: a copy of the program (drives are noexec)",
      "/data/bpm-samples-log.txt: only if the drive is read-only",
      "/run/bpm-samples.state: last settings, memory only",
      "/run/openmpc-page: shows its page through the Plugin Manager add-in and takes over its input socket while open, then puts it back"]},
  "content": {"source_complete": True, "third_party_cleared": True, "no_manufacturer_branding": True},
  "flags": {"root": True, "kernel_modules": False, "usb_gadget": False, "network": []},
}
json.dump(entry, open("dist/catalog-entry.json", "w"), indent=2)
