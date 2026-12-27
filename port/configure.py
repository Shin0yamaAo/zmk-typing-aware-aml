# SPDX-License-Identifier: MIT
"""Validate the resolved Zephyr 3.5 device tree, including child overrides."""
import pickle
import sys
from pathlib import Path


def prop(node, name, default=None):
    return node.props[name].val if name in node.props else default


def key_count(edt):
    # Mirror ZMK v0.3.0 matrix.h, including the largest physical layout.
    layouts = edt.compat2okay.get("zmk,physical-layout", [])
    if layouts:
        return max(len(prop(prop(n, "transform"), "map")) for n in layouts)
    transform = edt.chosen_node("zmk,matrix-transform")
    if transform:
        return len(prop(transform, "map"))
    scan = edt.chosen_node("zmk,kscan")
    if "row-gpios" in scan.props:
        return len(prop(scan, "row-gpios")) * len(prop(scan, "col-gpios"))
    if "input-gpios" in scan.props:
        return len(prop(scan, "input-gpios"))
    return prop(scan, "rows") * prop(scan, "columns")


def references(edt, detector):
    for listener in edt.compat2okay.get("zmk,input-listener", []):
        if prop(listener, "device").status != "okay":
            continue
        # input_listener.c uses DT_INST_FOREACH_CHILD, not just okay children.
        for route in [listener, *listener.children.values()]:
            for entry in prop(route, "input-processors", []):
                if entry and entry.controller is detector:
                    yield entry.data["param1"], entry.data["param2"]


def check(edt, studio):
    detectors = edt.compat2okay["typing-aware,aml"]
    if len(detectors) != 1:
        sys.exit("enable only one independent detector")
    node = detectors[0]
    pairs = set(references(edt, node))
    if not pairs:
        sys.exit("add a reference on an enabled central input listener")
    if len(pairs) != 1:
        sys.exit("different reference arguments; use the same layer and timeout everywhere")
    layer, timeout = pairs.pop()
    layers = sum(studio or n.status == "okay" for n in
                 edt.compat2okay["zmk,keymap"][0].children.values())
    count = key_count(edt)
    for name, value, low, high in [
        ("layer", layer, 1, layers - 1), ("timeout", timeout, 0, 2147483647),
        ("motion-window-ms", prop(node, "motion-window-ms"), 1, 2147483647),
        ("key-press-guard-ms", prop(node, "key-press-guard-ms"), 0, 2147483647),
        ("motion-threshold-counts", prop(node, "motion-threshold-counts"), 0, 2147483647),
    ]:
        if not low <= value <= high:
            sys.exit(f"set {name} to {low}..{high}")
    positions = set(prop(node, "excluded-positions", []))
    if any(not 0 <= p < count for p in positions):
        sys.exit(f"set excluded-positions to indices 0..{count-1}")
    symbols = prop(node, "exit-extra-keycodes", [])
    if any(not (0x70004 <= s <= 0x700a4 or 0x700b0 <= s <= 0x700dd) for s in symbols):
        sys.exit("use plain keyboard codes 0x70004..0x700a4 or 0x700b0..0x700dd in exit-extra-keycodes")
    # Match taa_is_exit_keycode: a disabled group cannot be re-enabled via extras.
    ranges = {"alpha": (4,29), "number-row": (30,39), "arrows": (79,82),
              "keypad-digits": (89,98), "language": (144,148)}
    codes = any(prop(node, "exit-" + name) for name in ranges) or any(
        not any(lo <= (s & 65535) <= hi for lo, hi in ranges.values()) for s in symbols)
    mode = prop(node, "exit-mode")
    effective = {"keycode": codes, "position": 0 < len(positions) < count, "none": False}[mode]
    if not effective and not timeout:
        sys.exit("no automatic exit; set a positive timeout or enable an effective key exit")
    if not effective and mode != "none":
        print("selected key exit is ineffective; configure it or select none for timeout only",
              file=sys.stderr)
    print(layer, timeout, count, mode, sep=";")


if __name__ == "__main__":
    sys.path.insert(0, str(Path(sys.argv[1]) / "scripts/dts/python-devicetree/src"))
    with open(sys.argv[2], "rb") as stream:
        check(pickle.load(stream), sys.argv[3] == "y")
