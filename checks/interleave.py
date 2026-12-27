# SPDX-License-Identifier: MIT
"""Run in an empty folder, with ZMK_APP pointing to the stock 0.3.0 app."""
from pathlib import Path
import os
import re
import shutil
import subprocess as sp

checks=Path(__file__).resolve().parent
cfg=Path("config").resolve()
probe=Path("probe").resolve()
cfg.mkdir(exist_ok=True)
(probe/"zephyr").mkdir(parents=True,exist_ok=True)
(probe/"zephyr/module.yml").write_text("name: taa-native-probe\nbuild:\n  cmake: .\n")
(probe/"CMakeLists.txt").write_text('target_sources(app PRIVATE "' + str(checks/"interleave.c") + '")\n')
shutil.copy(checks/"native/native_posix_64.conf",cfg)
template=(checks/"native/native_posix_64.keymap").read_text().split('&zip_typing_aware_aml {')[0]
template += """
&zip_typing_aware_aml {
    exit-mode = "position";
    excluded-positions = <0 2>;
    key-press-guard-ms = <GUARD>;
};
/ {
    combos {
        compatible = "zmk,combos";
        pair { timeout-ms = <45>; key-positions = <5 6>; bindings = <&kp LANG3>; };
    };
    keymap {
        compatible = "zmk,keymap";
        base { bindings = <&mmv MOVE_LEFT &kp J &kp B &lt 0 LANG1 &mt LSHIFT LANG2 &kp J &kp K &kp J &mo 1>; };
        mouse { bindings = <&trans &mkp LCLK &mkp RCLK &trans &trans &mkp LCLK &mkp LCLK &mkp LCLK &trans>; };
    };
};
&kscan { rows = <3>; columns = <3>; events = <
"""
# Plain J, excluded right click, interrupted layer tap, timed-out and completed combo,
# mod tap, then manual L1 + J (intentionally a left click).
def tap(n):
    return [(n,110),(n,130)]
sequence=(tap(1)+[(0,350),(0,130)]+tap(2)+[(3,20),(7,70),(3,60),(7,120)]+tap(5)+
          [(5,10),(6,60),(6,60),(5,120)]+tap(4)+[(8,100),(1,70),(1,70),(8,120)])
held=set()
for n,ms in sequence:
    action="RELEASE" if n in held else "PRESS"
    held.symmetric_difference_update([n])
    template+=f"ZMK_MOCK_{action}({n//3},{n%3},{ms})\n"
template+=">; };\n"
for guard in ["0","50"]:
    (cfg/"native_posix_64.keymap").write_text(template.replace("GUARD",guard))
    with open(guard+".build","w") as f:
        sp.run(["west","build","-c","-s",os.environ["ZMK_APP"],"-d","build","-b","native_posix_64",
                "--","-DCONFIG_ASSERT=y","-DZMK_CONFIG="+str(cfg),
                "-DZMK_EXTRA_MODULES="+str(checks.parent)+";"+str(probe)],
               check=True,stdout=f,stderr=sp.STDOUT)
    log=sp.check_output(["build/zephyr/zmk.exe"],text=True,timeout=30)
    Path(guard+".run").write_text(log)
    assert not [l for l in log.splitlines() if '<err>' in l and not l.endswith('zmk: USB endpoint is not supported')]
    keys=[(1 if s=="pressed" else -1)*int(k,16) for s,k in re.findall(
        r'hid_listener_keycode_(pressed|released): usage_page 0x07 keycode 0x([0-9a-fA-F]+)',log)]
    buttons=[int(k,16) for k in re.findall(r'Mouse buttons set to 0x([0-9a-fA-F]+)',log)]
    trace=re.findall(r'INTERLEAVE (\d+) layer=(\d)',log)
    print(guard,keys,buttons,trace,flush=True)
    # Tap-preferred LT emits LANG-down, replays J-down, then emits LANG-up.
    assert "Releasing key position event for position 7 pressed" in log
    assert "combo: releasing position event 5" in log
    assert keys==[13,-13,144,13,-144,-13,13,-13,146,-146,145,-145]
    first=log.split("INTERLEAVE 1 layer=0",1)[1].split("hid_listener_keycode_released:",1)[0]
    assert "Mouse buttons set" not in first
    assert ("layer 1 state 1" in first)==(guard=="0")
    if guard=="0":
        assert first.index("hid_listener_keycode_pressed:") < first.index("layer 1 state 1")
    assert buttons==[2,0,1,0]
    assert trace==[('1','0'),('7','0'),('5','0'),('5','0'),('1','1')]
    print("PASS position interleave guard",guard,flush=True)
