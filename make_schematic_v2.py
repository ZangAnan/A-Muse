#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate schematic SVG for wireless straightening comb V2.0"""
W, H = 1680, 1180
parts = []
def add(s): parts.append(s)
def rect(x,y,w,h,fill="#ffffff",stroke="#222",sw=1.6,rx=6):
    add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')
def line(x1,y1,x2,y2,stroke="#222",sw=1.6):
    add(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{stroke}" stroke-width="{sw}"/>')
def wire(points,stroke="#14532d",sw=2):
    p=" ".join(f"{x},{y}" for x,y in points)
    add(f'<polyline points="{p}" fill="none" stroke="{stroke}" stroke-width="{sw}"/>')
def dot(x,y,r=4,fill="#14532d"):
    add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{fill}"/>')
def text(x,y,s,size=17,anchor="middle",weight="normal",fill="#111",family="Noto Sans CJK SC, sans-serif"):
    add(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" font-weight="{weight}" fill="{fill}" font-family="{family}">{s}</text>')
def label(x,y,s,size=14,anchor="start",fill="#334155"):
    text(x,y,s,size=size,anchor=anchor,fill=fill)
def net(x,y,s):
    add(f'<rect x="{x-4}" y="{y-13}" width="{len(s)*8.6+10}" height="18" fill="#fef9c3" stroke="#a16207" stroke-width="0.8"/>')
    text(x+2,y,s,size=12.5,anchor="start",weight="bold",fill="#713f12")
def gnd(x,y):
    line(x,y,x,y+10,sw=1.6)
    line(x-12,y+10,x+12,y+10,sw=1.8); line(x-8,y+15,x+8,y+15,sw=1.6); line(x-3.5,y+20,x+3.5,y+20,sw=1.4)
    text(x,y+36,"GND",size=11)

add(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">')
add('<rect width="100%" height="100%" fill="#f8fafc"/>')
# Title
rect(20,16,W-40,64,fill="#0f172a",stroke="#0f172a",rx=10)
text(W/2,48,"无线直发梳 — 原理图电路图 V2.0（方案级）",size=27,weight="bold",fill="#ffffff")
text(W/2,72,"2S 21700 5000mAh · USB-C PD 65W 边充边用 · 双组 MCH · 合泰 HT66F2630 · NTC 10K 控温",size=16,fill="#cbd5e1")

# ---------- Section 1: USB-C + charger ----------
rect(30,100,500,330,fill="#ffffff",stroke="#0369a1",sw=2)
text(280,128,"① USB-C PD 输入与充电 — IP2368（65W）",size=19,weight="bold",fill="#0369a1")
# USB-C connector
rect(55,170,110,120,fill="#eff6ff",stroke="#222")
text(110,195,"J1",size=16,weight="bold"); text(110,218,"USB-C 母座",size=13)
label(60,248,"VBUS  D+ D−",size=12.5); label(60,268,"CC1 CC2 SBU",size=12.5)
# CC resistors
label(55,315,"CC、D+/D− 直连 U1（PD 协议在芯片内）",size=12.5)
label(55,338,"VBUS 入口：ESD 阵列 + 10µF/25V + 0.1µF",size=12.5)
label(55,361,"请求 20V 档（65W 适配器）",size=12.5)
# Charger IC
rect(255,165,235,150,fill="#f0f9ff",stroke="#222")
text(372,192,"U1  IP2368",size=18,weight="bold")
label(268,220,"升降压充电 Max 100W · PD3.0 输入",size=13); label(268,242,"电阻设定 2S · CC/CV 8.4V",size=13)
label(268,264,"充电电流上限 3.5A（0.7C，护电芯）",size=13); label(268,286,"向母线供电上限 5A / 42W（见功率分配）",size=13)
wire([(165,205),(255,205)]); net(178,196,"VBUS 5~20V")
# Inductor
wire([(372,315),(372,350)]); rect(330,350,84,26,fill="#fff7ed",stroke="#222")
text(372,368,"L1 升降压电感",size=13,weight="bold")
wire([(372,376),(372,405)]); net(382,402,"BAT+ → 电池包")
label(55,405,"电池 NTC（10k，贴电芯）→ U1 NTC 脚：充电温度保护",size=12.5)
wire([(255,275),(205,275),(205,395)]); label(60,390,"CHG 状态脚 → MCU（充电中/充满）",size=12)

# ---------- Section 2: Battery pack ----------
rect(560,100,500,330,fill="#ffffff",stroke="#b45309",sw=2)
text(810,128,"② 电池包 2S1P 21700 与保护",size=19,weight="bold",fill="#b45309")
rect(600,160,180,90,fill="#fffbeb",stroke="#222")
text(690,190,"BT1  2×21700 串联",size=16,weight="bold")
label(612,216,"7.4V 标称 / 8.4V 满电 · 5000mAh/节",size=13); label(612,236,"6.0V 放电截止（3.0V/节）",size=13)
rect(830,160,200,90,fill="#fffbeb",stroke="#222")
text(930,190,"U5  2S 保护 IC",size=16,weight="bold")
label(842,216,"HY2120 / S-8252 同类",size=13); label(842,236,"过充·过放·过流·短路",size=13)
wire([(780,205),(830,205)]); net(786,196,"B+ BM B−")
wire([(930,250),(930,300)]); net(872,292,"双 NMOS 开关")
wire([(690,250),(690,330),(930,330),(930,300)])
label(585,365,"PACK+ 输出 = 系统 VBAT（6.0~8.4V）",size=14)
label(585,390,"保护板选带均衡型（IP2368 不带单节均衡）",size=12.5)
label(585,412,"电芯同批次配对；F1 改 12A，镍带/引线按 10A 设计",size=12.5)

# ---------- Section 3: LDO + MCU ----------
rect(1090,100,560,330,fill="#ffffff",stroke="#15803d",sw=2)
text(1370,128,"③ 主控 — 合泰 HT66F2630 + 3.3V 电源",size=19,weight="bold",fill="#15803d")
rect(1140,155,120,55,fill="#f0fdf4",stroke="#222")
text(1200,180,"U4 HT7533",size=14,weight="bold"); text(1200,200,"LDO 3.3V",size=12)
wire([(1090+470,182),(1260,182)]); label(1280,175,"VBAT → LDO → 3.3V 供 MCU/LED/分压",size=12.5)
rect(1330,150,270,230,fill="#f0fdf4",stroke="#222")
text(1465,178,"U3  HT66F2630",size=18,weight="bold")
label(1345,206,"16NSOP · Flash 2K×16",size=13)
label(1345,228,"12-bit ADC×4 · PWM×1",size=13)
label(1345,256,"PWM_HEAT1（硬件 PWM）→ 加热组 1",size=13.5)
label(1345,280,"AN0 NTC温度  AN1 电池电压",size=13.5)
label(1345,304,"AN2 加热电流 1  AN3 加热电流 2",size=13.5)
label(1345,328,"HEAT2（软件 PWM）→ 加热组 2",size=13.5)
label(1345,352,"KEY 按键（唤醒）  LED1~LED7",size=13.5)
label(1145,250,"ICP 烧录口：VDD/GND/",size=12.5); label(1145,270,"ICPCK/ICPDA 预留焊盘",size=12.5)
label(1145,305,"去耦：VDD 0.1µF+10µF",size=12.5)
label(1145,330,"LVD 使能：低压关加热",size=12.5)
label(1145,365,"看门狗 WDT 使能",size=12.5)
label(1145,392,"待机：MCU Sleep，按键/",size=12.5); label(1145,410,"充电插入唤醒",size=12.5)

# ---------- Section 4: Dual heater ----------
rect(30,460,760,420,fill="#ffffff",stroke="#dc2626",sw=2)
text(410,488,"④ 双组加热功率级 — MCH×2 + 双 NMOS + 硬件保护链",size=19,weight="bold",fill="#dc2626")
wire([(70,545),(740,545)],stroke="#dc2626",sw=3); net(44,520,"VBAT")
rect(150,527,110,36,fill="#fef2f2",stroke="#222"); text(205,551,"TF1 热熔断",size=13,weight="bold")
rect(300,527,110,36,fill="#fef2f2",stroke="#222"); text(355,551,"TS1 温控器",size=13,weight="bold")
label(268,517,"一次性",size=11.5); label(408,517,"常闭·自恢复",size=11.5)
label(70,600,"Q1/Q2 NMOS：30V · Rds(on)≤10mΩ",size=12)
label(70,624,"栅极 100Ω 串联 + 10k 下拉（默认关断）",size=12)
label(70,700,"TF1 + TS1 串在母线，两组共用",size=12)
label(70,724,"不依赖软件，任一级动作即断双组加热",size=12)
# Branch A (group 1)
wire([(500,545),(500,580)])
rect(425,580,150,44,fill="#fee2e2",stroke="#b91c1c",sw=2)
text(500,600,"MCH1 加热片",size=14,weight="bold"); text(500,618,"1.8Ω（热态）",size=11.5)
wire([(500,624),(500,652)])
rect(450,652,100,40,fill="#eff6ff",stroke="#222"); text(500,678,"Q1 NMOS",size=13,weight="bold")
wire([(352,672),(450,672)]); net(238,662,"PWM_HEAT1")
wire([(500,692),(500,716)])
rect(435,716,130,32,fill="#fff7ed",stroke="#222"); text(500,738,"Rsh1 10mΩ/1W",size=12,weight="bold")
wire([(500,748),(500,772)]); gnd(500,772)
label(548,706,"电流1 → AN2",size=11.5)
# Branch B (group 2)
wire([(660,545),(660,580)])
rect(585,580,150,44,fill="#fee2e2",stroke="#b91c1c",sw=2)
text(660,600,"MCH2 加热片",size=14,weight="bold"); text(660,618,"1.8Ω（热态）",size=11.5)
wire([(660,624),(660,652)])
rect(610,652,100,40,fill="#eff6ff",stroke="#222"); text(660,678,"Q2 NMOS",size=13,weight="bold")
wire([(710,672),(752,672)]); net(700,640,"HEAT2")
wire([(660,692),(660,716)])
rect(595,716,130,32,fill="#fff7ed",stroke="#222"); text(660,738,"Rsh2 10mΩ/1W",size=12,weight="bold")
wire([(660,748),(660,772)]); gnd(660,772)
label(70,838,"电池供电：只开组 1，满电 39.2W / 4.67A（≤40W）｜ 插电：双组齐开，峰值 78W / 9.3A（满电瞬时）",size=12.5)
label(70,864,"每组独立限流 5.5A，双组总电流固件限 9.5A；平均功率按 §功率分配 动态限幅",size=12.5)

# ---------- Section 5: Sensing + UI ----------
rect(820,460,830,420,fill="#ffffff",stroke="#7c3aed",sw=2)
text(1235,488,"⑤ 采样、按键与 LED 显示",size=19,weight="bold",fill="#7c3aed")
# NTC divider (NTC upper, 2.2k lower)
text(950,525,"NTC 控温采样（AN0）",size=15,weight="bold")
label(855,552,"RT1 NTC 10k B3950（玻璃封装，耐温≥260℃，贴加热片）",size=12.5)
label(855,576,"供电经 Q3 PMOS 开关（采样才通电）；下臂 R5 100Ω 1%，节点并 10nF",size=12.5)
label(855,604,"160℃≈1.27V ｜ 180℃≈1.59V ｜ 200℃≈1.89V（计算值，须两点标定）",size=12.5)
label(855,628,"控温段约 20 counts/℃；10K 在 200℃ 仅约 75Ω，引线电阻须计入标定",size=12.5)
# VBAT divider
text(950,668,"电池电压采样（AN1）",size=15,weight="bold")
label(855,695,"VBAT → 200k / 100k 分压（1/3）→ AN1，满电 8.4V→2.80V",size=12.5)
label(855,719,"电量灯阈值（静置电压，负载时滤波补偿）：",size=12.5)
label(855,743,"≥7.9V 4灯 ｜ ≥7.5V 3灯 ｜ ≥7.1V 2灯 ｜ ≥6.6V 1灯 ｜ ≤6.2V 关机",size=12.5)
# Key
text(1370,525,"单按键 SW1",size=15,weight="bold")
label(1290,552,"GPIO 上拉输入 + 100nF 去抖",size=12.5)
label(1290,576,"长按 1.5s：开 / 关机",size=12.5)
label(1290,600,"短按：160→180→200℃ 循环",size=12.5)
label(1290,624,"关机态长按唤醒 MCU",size=12.5)
# LEDs
text(1370,668,"LED 显示（共 7 颗）",size=15,weight="bold")
label(1290,695,"D1~D4 电量（白/绿） D5~D7 档位（红/橙）",size=12.5)
label(1290,719,"每灯串 470Ω 接 GPIO，约 2~3mA",size=12.5)
label(1290,743,"充电时电量灯跑马/呼吸，充满常亮",size=12.5)
label(1290,767,"加热中对应档位灯常亮，升温中闪烁",size=12.5)
label(855,800,"状态逻辑、PID 控温与故障码（灯闪次数）见设计说明固件章节",size=12.5)

# Footer notes
rect(30,905,W-60,240,fill="#fffbeb",stroke="#92400e",sw=1.8)
text(60,938,"设计要点 / 打样前必核（高级硬件评审意见）",size=18,anchor="start",weight="bold",fill="#92400e")
notes=[
 "1. 双组策略：电池供电只开组 1（≤40W）；插 65W 适配器双组齐开快速升温，平均加热功率固件限约 55W，峰值不足部分由电池短时补足。",
 "2. 边充边用：IP2368 向母线供电上限 5A/42W、适配器优先；恒温后加热平均功率下降，充电自动提速（上限 3.5A）。",
 "3. 安全链独立于软件：热熔断 + 温控器 + 保护 IC 三级；双组各有独立 MOS 与电流采样。样机须做干烧/短路/NTC 开路短路失效试验。",
 "4. 续航（已定 5000mAh/节）：电池包约 37Wh，单组 40W 满功率约 47 分钟（按 85% 有效利用估算）；恒温后平均功率下降，实际更久，须实测。",
 "5. 本图为方案级：IP2368 / HT66F2630 逐脚连接与阻容值以 Datasheet 为准；加热回路按 10A 设计（2oz 铜），采样 Kelvin 引出。",
]
y=968
for n in notes:
    text(60,y,n,size=14.5,anchor="start",fill="#451a03"); y+=30
text(W/2,H-18,"豆包 · 高级硬件工程师方案输出 — V2.0  2026-11-21",size=13,fill="#64748b")
add('</svg>')
svg="\n".join(parts)
open("/home/hatch/workspace/projects/wireless-straightening-comb/schematic-v2.svg","w",encoding="utf-8").write(svg)
import cairosvg
cairosvg.svg2png(url="/home/hatch/workspace/projects/wireless-straightening-comb/schematic-v2.svg",
                 write_to="/home/hatch/workspace/projects/wireless-straightening-comb/schematic-v2.png",
                 output_width=2520, output_height=1770)
print("done", len(svg))
