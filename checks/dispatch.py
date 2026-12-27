# SPDX-License-Identifier: MIT
"""Run actual stock ZMK on native_posix_64. Use a fresh west workspace subfolder."""
from pathlib import Path
import sys
import re
import shutil
import os
import subprocess as sp

mod = Path(__file__).resolve().parents[1]
src = mod/"checks/native"
cfg = Path("dispatch-config").resolve()
cfg.mkdir(exist_ok=True)
shutil.copy(src/"native_posix_64.conf",cfg)
template = (src/"native_posix_64.keymap").read_text()
base = template.split("&kscan {")[0]
def tap(pos):
    return [(pos,120),(pos,100)]

def chord(a,b,ms):
    return [(a,ms),(b,60),(b,60),(a,100)]

move = tap(0)
combo = '/ { combos { compatible = "zmk,combos"; lang { timeout-ms = <45>; key-positions = <7 8>; bindings = <&kp LANG3>; }; }; };'
off = " ".join("/delete-property/ exit-"+g+";" for g in ("alpha","number-row","arrows","keypad-digits","language"))
codes = base.replace('"position"', '"keycode"').replace("&mkp LCLK","&trans")
many = codes.replace("&kp LSHIFT>", "&kp LCTRL &kp LSHIFT &lt 0 LANG1 &mt LSHIFT LANG2 &kp X &kp Y>") \
            .replace("&mkp RCLK &trans>", "&trans " * 6 + "&trans>") + combo
cases = [
    ("pos",base,move+tap(1),[[4]],"10",[]),
    ("click",base,move+tap(2),[],"1",[2,0]),
    ("none",codes.replace('"keycode"','"none"').replace("aml 1 0","aml 1 30000"),move+tap(1),[[4]],"1",[]),
    ("keys",many,move+chord(3,1,100)+chord(4,1,100)+move+tap(5)+move+tap(6)+move+chord(7,8,10),
     [[224,4],[225,4],[144],[145],[146]],"10101010",[]),
    ("semi",codes.replace("&kp A","&kp SEMI")+"&zip_typing_aware_aml { "+off+
     " exit-extra-keycodes = <SEMI>; };",move+tap(1),[[51]],"10",[]),
]
failed=[]
for name,data,keys,letters,states_wanted,buttons in cases:
    if set(sys.argv[1:]) - {"--recheck"} and name not in sys.argv[1:]: continue
    size=3 if name=="keys" else 2
    data += f"\n&kscan {{ rows = <{size}>; columns = <{size}>; events = <\n"
    held=set()
    for pos,ms in keys:
        op="RELEASE" if pos in held else "PRESS"
        held.symmetric_difference_update([pos])
        r,c=divmod(pos,size)
        data += f"ZMK_MOCK_{op}({r},{c},{ms})\n"
    if "--recheck" not in sys.argv:
        (cfg/"native_posix_64.keymap").write_text(data+">; };\n")
        with open(name+".build","w") as out:
            sp.run(["west","build","-c","-s",os.environ["ZMK_APP"],"-d","dispatch-build","-b","native_posix_64",
                    "--","-DCONFIG_ASSERT=y","-DZMK_CONFIG="+str(cfg),"-DZMK_EXTRA_MODULES="+str(mod)],
                   stdout=out,stderr=sp.STDOUT,check=True)
        log=sp.check_output(["dispatch-build/zephyr/zmk.exe"],text=True,timeout=15)
        Path(name+".run").write_text(log)
    else:
        log=Path(name+".run").read_text()
    # native_posix_64 has no USB endpoint, including in the unmodified ZMK fixture.
    errors = [l for l in log.splitlines() if "<err>" in l and not l.endswith("<err> zmk: USB endpoint is not supported")]
    events=[(s,int(k,16)) for s,k in re.findall(r'hid_listener_keycode_(pressed|released): usage_page 0x07 keycode 0x([0-9a-fA-F]+)', log)]
    actual=[int(k,16) for k in re.findall(r'Mouse buttons set to 0x([0-9a-fA-F]+)',log)]
    states=re.findall(r'layer_changed: layer 1 state ([01])',log)
    wanted=[]
    for group in letters:
        wanted += [("pressed",k) for k in group]+[("released",k) for k in reversed(group)]
    ok=events==wanted and actual==buttons and states==list(states_wanted) and not errors
    if not ok: failed.append(name)
    print("PASS" if ok else "FAIL",name,events,actual,states,flush=True)
assert not failed, failed
