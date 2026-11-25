# -*- coding: utf-8 -*-
"""生成 KiCad 原理图（.kicad_sch）：数据来自 parts_data.py（与 AD 导入包同源）。
画法：每个器件一个内嵌符号，逐脚短线 + 全局网络标号连接（EDA 常规做法）。"""
import sys, os, uuid
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts_data import P
from pinmaps import U1_PINS, U2_LEFT, U2_RIGHT, U3_LEFT, U3_RIGHT

def U(): return str(uuid.uuid4())
def esc(s): return s.replace("\\","\\\\").replace('"','\\"')
def fnum(v): return f"{v:.2f}".rstrip("0").rstrip(".") if abs(v-round(v))>1e-9 else str(int(round(v)))

# 引脚显示名（三大 IC 用手册脚名，其余用脚号本身）
PINNAMES = {}
for lst in (U1_PINS, U2_LEFT, U2_RIGHT, U3_LEFT, U3_RIGHT):
    for num, name, net, note in lst: PINNAMES[num] = name
REF_OF = {"U1": U1_PINS, "U2": U2_LEFT+U2_RIGHT, "U3": U3_LEFT+U3_RIGHT}
def pin_name(ref, pin):
    if ref in REF_OF:
        for num, name, net, note in REF_OF[ref]:
            if num == pin: return name
    return pin

def split_pins(ref, pins):
    """返回 (left[(pin,net)], right[(pin,net)])，left 自上而下、right 自上而下"""
    if ref == "U1": return pins[:5], pins[5:]
    if ref == "U2": return pins[:16], pins[16:]
    if ref == "U3": return pins[:10], pins[10:]
    n = len(pins); h = (n+1)//2
    return pins[:h], pins[h:]

FONT = '(effects (font (size 1.27 1.27)))'
def sym_def(ref, val, left, right):
    name = f"WSC_{ref}"
    n = max(len(left), len(right))
    top = (n-1)*1.27
    hh = top + 2.54
    pins = []
    for i,(pin,net) in enumerate(left):
        y = top - i*2.54
        pins.append(f'(pin passive line (at -10.16 {fnum(y)} 0) (length 2.54) (name "{esc(pin_name(ref,pin))}" {FONT}) (number "{esc(pin)}" {FONT}))')
    for i,(pin,net) in enumerate(right):
        y = top - i*2.54
        pins.append(f'(pin passive line (at 10.16 {fnum(y)} 180) (length 2.54) (name "{esc(pin_name(ref,pin))}" {FONT}) (number "{esc(pin)}" {FONT}))')
    return (f'(symbol "WSC:{name}" (pin_names (offset 1.016)) (exclude_from_sim no) (in_bom yes) (on_board yes)\n'
            f'(property "Reference" "{ref[0]}" (at 0 {fnum(hh+2.54)} 0) {FONT})\n'
            f'(property "Value" "{esc(val)}" (at 0 {fnum(-hh-2.54)} 0) {FONT})\n'
            f'(property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))\n'
            f'(property "Datasheet" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))\n'
            f'(symbol "{name}_1_1"\n'
            f'(rectangle (start -7.62 {fnum(hh)}) (end 7.62 {fnum(-hh)}) (stroke (width 0.254) (type default)) (fill (type background)))\n'
            + "\n".join(pins) + '))'), hh

def sym_def_2pin(ref, val):
    name = f"WSC_{ref}"
    return (f'(symbol "WSC:{name}" (pin_names (offset 1.016)) (exclude_from_sim no) (in_bom yes) (on_board yes)\n'
            f'(property "Reference" "{ref[0]}" (at 0 3.81 0) {FONT})\n'
            f'(property "Value" "{esc(val)}" (at 0 -3.81 0) {FONT})\n'
            f'(property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))\n'
            f'(property "Datasheet" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))\n'
            f'(symbol "{name}_1_1"\n'
            f'(rectangle (start -2.54 1.905) (end 2.54 -1.905) (stroke (width 0.254) (type default)) (fill (type background)))\n'
            f'(pin passive line (at -5.08 0 0) (length 2.54) (name "1" {FONT}) (number "1" {FONT}))\n'
            f'(pin passive line (at 5.08 0 180) (length 2.54) (name "2" {FONT}) (number "2" {FONT}))))'), 1.905

# ---- 布局 ----
placements = {}   # ref -> (x, y, kind, hh)
order = [p[0] for p in P]
big = ["U1","U2","U3"]
x = 70.0
for ref in big:
    placements[ref] = [x, 62.0]; x += 150.0
rest = [r for r in order if r not in big]
boxes = [r for r in rest if len(dict(P)[r][3]) > 2] if False else None
parts = {p[0]: p for p in P}
multi = [r for r in rest if len(parts[r][3]) > 2]
two = [r for r in rest if len(parts[r][3]) <= 2]
cx, cy = 45.0, 130.0
for ref in multi:
    placements[ref] = [cx + 35.0, cy]; cx += 105.0
    if cx > 1090.0: cx = 45.0; cy += 62.0
cy += 68.0; cx = 45.0
for ref in two:
    placements[ref] = [cx + 30.0, cy]; cx += 100.0
    if cx > 1090.0: cx = 45.0; cy += 40.0

lib_syms, instances, wires, labels, ncs, texts = [], [], [], [], [], []
def sheet_pt(ix, iy, lx, ly): return (ix + lx, iy - ly)

for ref, val, fp, pins, note in P:
    left, right = split_pins(ref, pins)
    ix, iy = placements[ref]
    if len(pins) == 2 and ref not in big:
        sd, hh = sym_def_2pin(ref, val)
        pin_geo = [(pins[0], -5.08, 0.0, "L"), (pins[1], 5.08, 0.0, "R")]
    else:
        sd, hh = sym_def(ref, val, left, right)
        n = max(len(left), len(right)); top = (n-1)*1.27
        pin_geo = []
        for i, pn in enumerate(left): pin_geo.append((pn, -10.16, top - i*2.54, "L"))
        for i, pn in enumerate(right): pin_geo.append((pn, 10.16, top - i*2.54, "R"))
    lib_syms.append(sd)
    pin_uids = "\n".join(f'(pin "{esc(g[0][0])}" (uuid "{U()}"))' for g in pin_geo)
    instances.append(
        f'(symbol (lib_id "WSC:WSC_{ref}") (at {fnum(ix)} {fnum(iy)} 0) (unit 1) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (fields_autoplaced yes) (uuid "{U()}")\n'
        f'(property "Reference" "{ref}" (at {fnum(ix)} {fnum(iy-hh-3.5)} 0) {FONT})\n'
        f'(property "Value" "{esc(val)}" (at {fnum(ix)} {fnum(iy+hh+3.5)} 0) {FONT})\n'
        f'(property "Footprint" "{esc(fp)}" (at {fnum(ix)} {fnum(iy)} 0) (effects (font (size 1.27 1.27)) hide))\n'
        f'(property "Datasheet" "" (at {fnum(ix)} {fnum(iy)} 0) (effects (font (size 1.27 1.27)) hide))\n'
        + pin_uids + ')')
    for (pin, net), lx, ly, side in pin_geo:
        ax, ay = sheet_pt(ix, iy, lx, ly)
        if net == "NC":
            ncs.append(f'(no_connect (at {fnum(ax)} {fnum(ay)}) (uuid "{U()}"))')
            continue
        ex = ax - 7.62 if side == "L" else ax + 7.62
        wires.append(f'(wire (pts (xy {fnum(ax)} {fnum(ay)}) (xy {fnum(ex)} {fnum(ay)})) (stroke (width 0) (type default)) (uuid "{U()}"))')
        ang = 180 if side == "L" else 0
        just = "right" if side == "L" else "left"
        labels.append(f'(global_label "{esc(net)}" (shape bidirectional) (at {fnum(ex)} {fnum(ay)} {ang}) (fields_autoplaced yes) (effects (font (size 1.27 1.27)) (justify {just})) (uuid "{U()}") (property "Intersheetrefs" "${{INTERSHEET_REFS}}" (at {fnum(ex)} {fnum(ay)} {ang}) (effects (font (size 1.27 1.27)) hide)))')

texts.append(f'(text "无线直发梳 V5.0 — KiCad 原理图（逐脚版，数据与 AD 导入包同源）" (at 40 22 0) (effects (font (size 6 6) bold) (justify left)) (uuid "{U()}"))')
texts.append(f'(text "连接方式：每脚短线 + 全局网络标号，同名标号即电气连接；NC 脚已打无连接标记。引脚定义：U1 CH224K 手册 1G / U2 TI SLUSD83C / U3 Holtek V1.50。" (at 40 32 0) (effects (font (size 3.5 3.5)) (justify left)) (uuid "{U()}"))')
texts.append(f'(text "主控区 U1 / U2 / U3" (at 40 44 0) (effects (font (size 4.5 4.5) bold) (justify left)) (uuid "{U()}"))')
texts.append(f'(text "多脚器件区" (at 40 112 0) (effects (font (size 4.5 4.5) bold) (justify left)) (uuid "{U()}"))')

sch = ('(kicad_sch (version 20230121) (generator "eeschema") (generator_version "7.0")\n'
       f'(uuid "{U()}")\n(paper "A0")\n'
       '(title_block (title "无线直发梳主板 V5.0") (date "2026-11-21") (rev "5.0") (company "Doubao HW") (comment 1 "逐脚版：U1 CH224K / U2 BQ25713 / U3 HT66F018"))\n'
       '(lib_symbols\n' + "\n".join(lib_syms) + ')\n'
       + "\n".join(texts + instances + wires + labels + ncs) + '\n'
       '(sheet_instances (path "/" (page "1")))\n)')
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "kicad", "wireless_comb.kicad_sch")
os.makedirs(os.path.dirname(out), exist_ok=True)
open(out, "w", encoding="utf-8").write(sch)
print("written", out, len(sch))
