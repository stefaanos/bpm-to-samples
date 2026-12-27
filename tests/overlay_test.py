"""Plays the display add-in: checks show, touch, picture format and clean hand-back, on the real ARM binary."""
import os, socket, subprocess, sys, tempfile, time
d = tempfile.mkdtemp(); p = lambda n: os.path.join(d, n); here = os.path.dirname(os.path.abspath(__file__))
manager = socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM); manager.bind(p("input.sock")); ino = os.stat(p("input.sock")).st_ino
open(p("check.c"), "w").write('#define _GNU_SOURCE\n#include <stdio.h>\n#include "%s/pmframe_openmpc.h"\nint main(int c,char**v){static uint32_t px[1280*800];return pm_frame_read(v[1],px,1280,800)?1:0;}\n' % here)
subprocess.run(["gcc", "-w", p("check.c"), "-o", p("check")], check=True)
def wait(cond):
    for _ in range(100):
        if cond(): return True
        time.sleep(0.1)
    return False
def start():
    a = subprocess.Popen(sys.argv[1:], env={**os.environ, "BPM_DIR": d, "BPM_NOCHECK": "1"})
    assert wait(lambda: os.path.exists(p("open"))), "did not open"
    return a
bad = 0
def ok(name, c):
    global bad; bad += not c; print("PASS" if c else "FAIL", "overlay", name)
a = start(); ok("picture readable by the add-in's own parser", subprocess.run([p("check"), p("frame.png")]).returncode == 0)
t = socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM); before = open(p("frame.png"), "rb").read()
t.sendto(b"down 1011 46", p("input.sock")); ok("touch redraws", wait(lambda: open(p("frame.png"), "rb").read() != before))
t.sendto(b"leave", p("input.sock")); ok("closes on leave", a.wait(10) == 0)
def clean(): return not os.path.exists(p("frame.png")) and not os.path.exists(p("open")) and os.stat(p("input.sock")).st_ino == ino
ok("Manager socket restored", clean())
a = start(); os.unlink(p("open")); ok("closes on EXIT/MENU", a.wait(10) == 0 and clean())
a = start(); a.terminate(); ok("closes on kill", a.wait(10) == 0 and clean())
# settings survive closing and reopening
a = start(); t.sendto(b"down 1011 46", p("input.sock")); wait(lambda: os.path.exists(p("bpm.state"))); time.sleep(0.5)
kept = open(p("frame.png"), "rb").read(); t.sendto(b"leave", p("input.sock")); a.wait(10)
a = start(); ok("previous session restored", wait(lambda: os.path.exists(p("frame.png")) and open(p("frame.png"), "rb").read() == kept)); a.terminate(); a.wait(10)
# real add-in detection: a program file called MPC whose process name is "MPC 3 Main", as on the device
open(p("mpc.c"), "w").write('#include <sys/prctl.h>\n#include <unistd.h>\nint main(){prctl(PR_SET_NAME,"MPC 3 Main");sleep(60);}\n')
subprocess.run(["gcc", p("mpc.c"), "-o", p("MPC")], check=True)
mpc = subprocess.Popen([p("MPC")]); time.sleep(0.3); open(p("swap"), "w").write("%d\n" % mpc.pid)
a = subprocess.Popen(sys.argv[1:], env={**os.environ, "BPM_DIR": d}); ok("finds an MPC named 'MPC 3 Main'", wait(lambda: os.path.exists(p("open"))))
a.terminate(); a.wait(10); mpc.kill()
sys.exit(bad)
