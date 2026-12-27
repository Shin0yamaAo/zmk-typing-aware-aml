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
(probe/"CMakeLists.txt").write_text('target_sources(app PRIVATE "' + str(checks/"report_probe.c") + '")\n')
shutil.copy(checks/"native/native_posix_64.conf",cfg)
template=(checks/"native/native_posix_64.keymap").read_text().split('&mmv_input_listener {')[0]
# In ZMK v0.3.0 the mock scanner waits the specified time after the current event.
# Hold two independent left-click keys, then wait beyond expiry with one still down.
template+="""
&mmv_input_listener { input-processors = <&zip_typing_aware_aml 1 350>; };
&mkp_input_listener { input-processors = <&zip_typing_aware_aml 1 350>; };
/ {
    keymap {
        compatible = "zmk,keymap";
        base { bindings = <&none &kp J &kp K &none>; };
        mouse { bindings = <&trans &mkp LCLK &mkp LCLK &trans>; };
    };
};
&kscan { rows = <2>; columns = <2>; events = <
    ZMK_MOCK_PRESS(0,0,100)
    ZMK_MOCK_RELEASE(0,0,50)
    ZMK_MOCK_PRESS(0,1,50)
    ZMK_MOCK_PRESS(1,0,50)
    ZMK_MOCK_RELEASE(0,1,500)
    ZMK_MOCK_RELEASE(1,0,100)
    ZMK_MOCK_PRESS(1,1,400)
    ZMK_MOCK_RELEASE(1,1,100)
>; };
"""
(cfg/"native_posix_64.keymap").write_text(template)
with open("report.build","w") as f:
    sp.run(["west","build","-c","-s",os.environ["ZMK_APP"],"-d","build","-b","native_posix_64",
            "--","-DCONFIG_ASSERT=y","-DZMK_CONFIG="+str(cfg),
            "-DZMK_EXTRA_MODULES="+str(checks.parent)+";"+str(probe)],
           check=True,stdout=f,stderr=sp.STDOUT)
log=sp.check_output(["build/zephyr/zmk.exe"],text=True,timeout=30)
Path("report.run").write_text(log)
buttons=[int(k,16) for k in re.findall(r'Mouse buttons set to 0x([0-9a-fA-F]+)',log)]
trace=re.findall(r'REPORT (\d+) down=(\d) layer=(\d)',log)
states=re.findall(r'layer_changed: layer 1 state ([01])',log)
print(trace,buttons,states)
assert not [l for l in log.splitlines() if '<err>' in l and not l.endswith('zmk: USB endpoint is not supported')]
assert not re.search(r'hid_listener_keycode_(pressed|released):',log)
assert buttons==[1,1,1,0] and states==['1','0']
assert trace==[tuple(t) for t in ['010','001','111','211','101','201','311','300']]
print("PASS mixed motion/wheel, two LCLKs, last-release timeout")
