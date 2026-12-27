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
(probe/"CMakeLists.txt").write_text('target_sources(app PRIVATE "' + str(checks/"button_frames.c") + '")\n')
shutil.copy(checks/"native/native_posix_64.conf",cfg)
template=(checks/"native/native_posix_64.keymap").read_text().split('&mmv_input_listener {')[0]
# Position 0 steps the probe. Position 1 resets the automatic layer between
# cases. Each delay follows its event on the v0.3.0 mock scanner.
template+="""
&mmv_input_listener { input-processors = <&zip_typing_aware_aml 1 350>; };
/ {
    keymap {
        compatible = "zmk,keymap";
        base { bindings = <&none &kp A &none &none>; };
        mouse { bindings = <&trans &trans &trans &trans>; };
    };
};
&kscan { rows = <2>; columns = <2>; events = <
"""
for case in ([100,500],[100,50,500,500,200,300],[100,50,500,500,200,300],[100,500]):
    for i,delay in enumerate(case):
        op="PRESS" if i%2==0 else "RELEASE"
        template+=f"ZMK_MOCK_{op}(0,0,{delay})\n"
    template+="ZMK_MOCK_PRESS(0,1,100)\nZMK_MOCK_RELEASE(0,1,100)\n"
template+="ZMK_MOCK_PRESS(0,0,50)\nZMK_MOCK_RELEASE(0,0,50)\n>; };\n"
(cfg/"native_posix_64.keymap").write_text(template)
with open("frames.build","w") as f:
    sp.run(["west","build","-c","-s",os.environ["ZMK_APP"],"-d","build","-b","native_posix_64",
            "--","-DCONFIG_ASSERT=y","-DZMK_CONFIG="+str(cfg),
            "-DZMK_EXTRA_MODULES="+str(checks.parent)+";"+str(probe)],
           check=True,stdout=f,stderr=sp.STDOUT)
log=sp.check_output(["build/zephyr/zmk.exe"],text=True,timeout=30)
Path("frames.run").write_text(log)
buttons=[int(k,16) for k in re.findall(r'Mouse buttons set to 0x([0-9a-fA-F]+)',log)]
trace=[int(v) for v in re.findall(r'FRAME \d+ layer=(\d)',log)]
states=re.findall(r'layer_changed: layer 1 state ([01])',log)
print("layers before frames",trace,"buttons",buttons,"layer transitions",states,flush=True)
assert not [l for l in log.splitlines() if '<err>' in l and not l.endswith('zmk: USB endpoint is not supported')]
assert buttons==[1,0]+[1,1,1,0]*2+[1,0]
assert states==list('10'*4)
assert trace==[0,1]+[0,1,1,1,1,1]*2+[0,1,0,0]
# Last HID release to expiry should be one timeout plus tick rounding.
def times(pattern):
    return [int(m)*60000+int(s)*1000+int(ms) for m,s,ms in re.findall(
        r'\[00:(\d+):(\d+)\.(\d+),\d+\].*'+pattern,log)]
last=times('Button 0 count: 0')
expiry=times('layer_changed: layer 1 state 0')
delta=[b-a for a,b in zip(last,expiry)]
print('HID release to expiry (ms)',delta,flush=True)
assert len(delta)==4 and all(350<=ms<=355 for ms in delta)
print("PASS native per-report press then release, duplicate masks, delayed sync and expiry")
