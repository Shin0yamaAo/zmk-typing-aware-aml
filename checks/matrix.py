# SPDX-License-Identifier: MIT
"""Run in an empty directory under west, with ZMK_APP set."""
import os
import sys
from pathlib import Path
import subprocess
import shutil

mod = Path(__file__).resolve().parents[1]
src = mod / "checks/native"
fixture = Path("matrix-config").resolve()
fixture.mkdir()
shutil.copy(src/"native_posix_64.conf", fixture)
original = (src/"native_posix_64.keymap").read_text()
off = " ".join("/delete-property/ exit-"+k+";" for k in
               ("alpha","arrows","keypad-digits","number-row","language"))
prefix = "Typing-Aware AML:"
noexit = "no automatic exit"
warn = "selected key exit"
none = 'exit-mode = "none";'
code = 'exit-mode = "keycode";'
empty = "/delete-property/ excluded-positions;"
allpos = "excluded-positions = <0 1 1 2 3>;"
child = "&mmv_input_listener { scroll { layers = <1>; input-processors = <&zip_typing_aware_aml PAIR>; }; };"
cases = [
    ("none", "1 10", none, "", ""),
    ("positive-empty", "1 10", empty, "", warn),
    ("positive-A", "1 10", code+off+"exit-extra-keycodes = <A>;", "", warn),
    ("positive-all", "1 10", allpos, "", warn),
    ("zero-code", "1 0", code, "", ""),
    ("zero-semi", "1 0", code+off+"exit-extra-keycodes = <SEMI>;", "", ""),
    ("equal", "1 0", "", child.replace("PAIR","1 0")+
     "&mkp_input_listener { input-processors = <&zip_typing_aware_aml 1 0>; };", ""),
    ("zero-none","1 0",none,"",noexit),
    ("zero-empty","1 0",empty,"",noexit),
    ("zero-all","1 0",allpos,"",noexit),
    ("zero-groups","1 0",code+off,"",noexit),
    ("zero-A","1 0",code+off+"exit-extra-keycodes = <A>;","",noexit),
    ("conflict","1 0","",child.replace("PAIR","1 10"),"different reference"),
    ("conflict-layer","1 0","",child.replace("PAIR","0 0"),"different reference"),
    ("reserved","1 0",code+off+"exit-extra-keycodes = <0x700a5>;","","use plain"),
    ("no-pointing","1 10","","","enable CONFIG_ZMK_POINTING"),
    ("empty-groups","1 10",code+off,"",warn),
    ("second","1 0","","/ { another { compatible = \"typing-aware,aml\"; #input-processor-cells = <2>; }; };","enable only one"),
    ("missing","1 0","","&mmv_input_listener { /delete-property/ input-processors; };","add a reference"),
    ("layer0","0 10","","","set layer"),
    ("layer2","2 10","","","set layer"),
    ("negative","1 (-1)","","","set timeout"),
    ("large","1 0x80000000","","","set timeout"),
    ("position","1 10","excluded-positions = <4>;","","set excluded"),
    ("window","1 0","motion-window-ms = <0>;","","set motion-window"),
    ("distance","1 0","motion-threshold-counts = <(-1)>;","","set motion-threshold"),
    ("guard","1 0","key-press-guard-ms = <(-1)>;","","set key-press-guard"),
    ("symbols","1 0","exit-extra-keycodes = <0>;","","use plain"),
    ("mode","1 10",'exit-mode = "invalid";',"","schema"),
    ("scope","1 10",'activation-scope = "invalid";',"","schema"),
    ("old","1 10","timeout-ms = <40>;","","schema"),
    ("arity","1","","","schema"),
]
failures = []
for name,pair,params,extra,expected in cases:
    if sys.argv[1:] and name not in sys.argv[1:]: continue
    keymap = original.replace("aml 1 0>", "aml "+pair+">")
    keymap += "\n&zip_typing_aware_aml { "+params+" };\n"+extra+"\n"
    if name=="no-pointing":
        keymap = keymap.split("&mmv_input_listener")[0]
    (fixture/"native_posix_64.keymap").write_text(keymap)
    cmd = ["west","build","-c","-s",os.environ["ZMK_APP"],"-d","matrix-build","-b","native_posix_64"]
    if expected not in ("",warn):
        cmd.append("--cmake-only")
    result = subprocess.run(cmd+["--","-DCONFIG_ZMK_POINTING="+("n" if name=="no-pointing" else "y"),"-DZMK_CONFIG="+str(fixture),"-DZMK_EXTRA_MODULES="+str(mod)],
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    out = result.stdout
    Path(name+".log").write_text(out)
    ok = (result.returncode == 0) == (expected in ("",warn))
    if expected=="schema":
        ok &= "devicetree error" in out
    else:
        ok &= prefix+" "+expected in out if expected else prefix not in out
    print("PASS" if ok else "FAIL", name, result.returncode, expected, flush=True)
    if not ok: failures.append(name)
assert not failures, failures
