# -*- coding: utf-8 -*-
"""生成 AD 导入包：connections.csv（逐脚连接表）/ netlist.net（Protel 网表）/ bom.csv
引脚数据来自 pinmaps.py（已按原厂手册核实）+ 本文件外围器件表。"""
import sys, os, csv
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pinmaps import U1_PINS, U2_LEFT, U2_RIGHT, U3_LEFT, U3_RIGHT

OUT = os.path.dirname(os.path.abspath(__file__))
# (位号, 型号/值, 封装, [(脚, 网络)], 备注)
P = []
def add(ref, val, fp, pins, note=""): P.append((ref, val, fp, pins, note))

add("J1","USB-C 母座 16P 中沉式","USB-C-16P",
    [("A1","GND"),("A4","VBUS_15V"),("A5","CC1"),("A6","USB_DP"),("A7","USB_DM"),("A9","VBUS_15V"),
     ("B1","GND"),("B4","VBUS_15V"),("B5","CC2"),("B6","USB_DP"),("B7","USB_DM"),("B9","VBUS_15V"),
     ("A8","NC"),("B8","NC"),("A12","GND"),("B12","GND"),("SHELL","GND")],"D+/D- 双面并联；SBU 悬空")
add("U1","CH224K","ESSOP-10",[(n,net) for n,_,net,_ in U1_PINS],"引脚按 WCH 手册 1G §4.3")
add("U2","BQ25713RSNR","WQFN-32",[(n,net) for n,_,net,_ in (U2_LEFT+U2_RIGHT)]+[("PAD","GND")],"引脚按 TI SLUSD83C Table 7-1")
add("U3","HT66F018","SOP-20",[(n,net) for n,_,net,_ in (U3_LEFT+U3_RIGHT)],"引脚按 Holtek V1.50 引脚图（20 SOP-A）")
add("U4","HT7533-1","SOT-89",[("1","GND"),("2","SYS"),("3","+3V3")],"脚序以 HT7533 手册为准（此为功能对应）")
add("U5","2S 保护 IC（HY2120/S-8252 同类，带均衡）","SOP-8",
    [("VDD","CELL_P"),("VC","CELL_MID"),("VSS","CELL_N"),("VM","GND"),("CO","PROT_G1"),("DO","PROT_G2")],
    "功能级脚位，按最终所选型号手册连接")
add("U6","ESD 阵列 PRTR5V0U2X 同类","SOT-23-6",
    [("1","VBUS_15V"),("2","GND"),("3","CC1"),("4","CC2"),("5","USB_DP"),("6","USB_DM")],"功能级脚位，按所选型号手册")
add("Q10","双 NMOS 8205A 同类","SOT-23-6",
    [("1","CELL_N"),("2","PROT_N1"),("3","PROT_G1"),("4","PROT_G2"),("5","PROT_N1"),("6","GND")],
    "串于电池负极通路；脚序按所选型号手册复核")
add("J3","电池包接口 3P","JST-PH-3P",[("1","CELL_P"),("2","CELL_MID"),("3","CELL_N")],"")
add("F1","保险丝 12A","贴片 2410",[("1","CELL_P"),("2","PACK_P")],"电池包正极引出线")
add("Q5","P-MOS BATFET 30V Rds≤10mΩ","SO-8",[("S","BAT_S"),("G","GATE_Q5"),("D","PACK_P")],"BQ25713 BATDRV 驱动")
for r,(g,s) in {"Q6":("GATE_Q6","SW1"),"Q7":("GATE_Q7","SW1"),"Q8":("GATE_Q8","SW2"),"Q9":("GATE_Q9","SW2")}.items():
    d = "VBUS_CHG" if r in("Q6",) else ("GND" if r in("Q7","Q8") else "SYS")
    add(r,"N-MOS 30V Rds≤10mΩ","SO-8",[("D",d),("G",g),("S",s)],"BQ25713 升降压功率桥")
add("L1","2.2µH Isat≥8A DCR≤10mΩ","SMD-7x7",[("1","SW1"),("2","SW2")],"")
add("RAC","10mΩ 1%","2512",[("1","VBUS_15V"),("2","VBUS_CHG")],"输入电流采样（ACP/ACN 开尔文）")
add("RSR","10mΩ 1% 2W","2512",[("1","SYS"),("2","BAT_S")],"电池电流采样（SRP/SRN 开尔文，耐 7A 放电）")
add("R5","1Ω","0603",[("1","VBUS_CHG"),("2","VBUS_F")],"U2 VBUS 脚滤波（手册推荐）")
add("C9","0.47µF","0603",[("1","VBUS_F"),("2","GND")],"")
add("R7","10Ω（TBD）","0603",[("1","VBUS_15V"),("2","ACP")],"ACP 滤波，数值按手册 §10 复核")
add("R8","10Ω（TBD）","0603",[("1","VBUS_CHG"),("2","ACN")],"ACN 滤波，数值按手册 §10 复核")
add("C13","0.1µF（TBD）","0603",[("1","ACP"),("2","ACN")],"采样差分滤波")
add("R9","137kΩ 1%","0603",[("1","IADPT"),("2","GND")],"配 2.2µH（手册 Table 7-1）")
add("C11","100pF","0603",[("1","IADPT"),("2","GND")],"")
add("R10","10kΩ","0603",[("1","+3V3"),("2","CHRG_OK")],"CHRG_OK 上拉")
add("TP2","测试点","TP",[("1","CHRG_OK")],"")
add("R11","10kΩ","0603",[("1","GND"),("2","OTG/VAP")],"禁用 OTG/VAP 下拉")
add("R12","10Ω","0603",[("1","REGN"),("2","VDDA")],"VDDA 供电")
add("C10","1µF","0603",[("1","VDDA"),("2","GND")],"")
add("C8","3.3µF","0805",[("1","REGN"),("2","GND")],"")
add("R13","30kΩ 1%","0603",[("1","REGN"),("2","CELL_CFG")],"CELL 分压上臂 → 40% = 2S")
add("R14","20kΩ 1%","0603",[("1","CELL_CFG"),("2","GND")],"CELL 分压下臂；CELL_CFG 脚禁止挂电容")
add("R15","17kΩ 1%","0603",[("1","REGN"),("2","ILIM_HIZ")],"ILIM 分压上臂")
add("R16","10kΩ 1%","0603",[("1","ILIM_HIZ"),("2","GND")],"ILIM ≈ (2.22-1)/(40×10mΩ) ≈ 3.0A")
add("R17","10kΩ","0603",[("1","+3V3"),("2","I2C_SCL")],"I2C 上拉")
add("R18","10kΩ","0603",[("1","+3V3"),("2","I2C_SDA")],"I2C 上拉")
add("C7","0.047µF","0603",[("1","BTST1"),("2","SW1")],"自举电容（手册 Table 7-1）")
add("C12","0.047µF","0603",[("1","BTST2"),("2","SW2")],"自举电容")
add("RC1","补偿电阻（TBD 按 EVM）","0603",[("1","COMP1"),("2","COMP1_N")],"")
add("CC1","补偿电容（TBD 按 EVM）","0603",[("1","COMP1_N"),("2","GND")],"")
add("RC2","补偿电阻（TBD 按 EVM）","0603",[("1","COMP2"),("2","COMP2_N")],"")
add("CC2","补偿电容（TBD 按 EVM）","0603",[("1","COMP2_N"),("2","GND")],"")
add("C14","0.1µF","0603",[("1","SRP"),("2","GND")],"采样共模滤波")
add("C15","0.1µF","0603",[("1","SRN"),("2","GND")],"采样共模滤波")
add("C16","0.1µF","0603",[("1","SRP"),("2","SRN")],"采样差分滤波")
add("C2","10µF 25V","0805",[("1","VBUS_15V"),("2","GND")],"输入电容")
add("C3","10µF 25V","0805",[("1","VBUS_15V"),("2","GND")],"输入电容")
add("C4","0.1µF","0603",[("1","VBUS_15V"),("2","GND")],"")
add("C5","22µF 16V","1206",[("1","SYS"),("2","GND")],"SYS 母线储能")
add("C6","22µF 16V","1206",[("1","SYS"),("2","GND")],"SYS 母线储能")
add("R1","510Ω 0.25W","1206",[("1","VBUS_15V"),("2","CH224_VDD")],"CH224K VDD 串联供电（并联稳压，限流）")
add("C1","1µF","0603",[("1","CH224_VDD"),("2","GND")],"")
add("R2","56kΩ 1%","0603",[("1","CFG1"),("2","GND")],"固定请求 15V（WCH 手册 §5.2.1）")
add("R3","10kΩ（复核）","0603",[("1","VBUS_15V"),("2","VBUS_SENSE")],"CH224K VBUS 检测串阻，按 WCH 参考电路复核")
add("R4","10kΩ","0603",[("1","+3V3"),("2","PG_CH224")],"PG 上拉")
add("TP1","测试点","TP",[("1","PG_CH224")],"")
add("C17","10µF","0805",[("1","SYS"),("2","GND")],"LDO 输入")
add("C18","10µF","0805",[("1","+3V3"),("2","GND")],"LDO 输出")
add("C19","0.1µF","0603",[("1","+3V3"),("2","GND")],"MCU 去耦")
add("J2","ICP 烧录口 4P","HDR-4P",[("1","+3V3"),("2","GND"),("3","LED4"),("4","LED5")],"ICPDA=LED4 网，ICPCK=LED5 网（与 LED 共用）")
add("TF1","热熔断（一次性，温度 TBD）","径向引线",[("1","SYS"),("2","HEAT_N1")],"串于加热母线")
add("TS1","温控器（常闭，温度 TBD）","贴装/引线",[("1","HEAT_N1"),("2","HEAT_BUS")],"串于加热母线")
add("MCH1","MCH 主加热片 1.8Ω 热态","焊盘/引线",[("1","HEAT_BUS"),("2","H1_D")],"≤40W")
add("MCH2","MCH 辅助加热片 3.6Ω 热态","焊盘/引线",[("1","HEAT_BUS"),("2","H2_D")],"恒 15W")
add("Q1","N-MOS 30V Rds≤10mΩ","DPAK",[("D","H1_D"),("G","GATE1"),("S","SH1")],"加热组 1 开关")
add("Q2","N-MOS 30V Rds≤10mΩ","DPAK",[("D","H2_D"),("G","GATE2"),("S","SH2")],"加热组 2 开关")
add("RG1","100Ω","0603",[("1","PWM_HEAT1"),("2","GATE1")],"栅极串阻")
add("RG2","100Ω","0603",[("1","PWM_HEAT2"),("2","GATE2")],"栅极串阻")
add("RPD1","10kΩ","0603",[("1","GATE1"),("2","GND")],"栅极下拉（默认关断）")
add("RPD2","10kΩ","0603",[("1","GATE2"),("2","GND")],"栅极下拉（默认关断）")
add("RSH1","10mΩ 1W","2512",[("1","SH1"),("2","GND")],"组 1 电流采样")
add("RSH2","10mΩ 1W","2512",[("1","SH2"),("2","GND")],"组 2 电流采样")
add("RS1","1kΩ","0603",[("1","SH1"),("2","HEAT_I1")],"采样隔离/滤波")
add("RS2","1kΩ","0603",[("1","SH2"),("2","HEAT_I2")],"采样隔离/滤波")
add("CS1","10nF","0603",[("1","HEAT_I1"),("2","GND")],"")
add("CS2","10nF","0603",[("1","HEAT_I2"),("2","GND")],"")
add("Q3","P-MOS AO3401 同类","SOT-23",[("S","+3V3"),("G","NTC_PWR"),("D","NTC_TOP")],"NTC 采样电源开关")
add("RPU3","100kΩ","0603",[("1","+3V3"),("2","NTC_PWR")],"Q3 栅极上拉（MCU 高阻时默认关）")
add("RT1","NTC 10k B3950 玻璃封装","引线",[("1","NTC_TOP"),("2","NTC_SENSE")],"贴热板中间，耐温 ≥260℃")
add("R19","100Ω 1%","0603",[("1","NTC_SENSE"),("2","GND")],"NTC 分压下臂")
add("C20","10nF","0603",[("1","NTC_SENSE"),("2","GND")],"")
add("R20","200kΩ 1%","0603",[("1","SYS"),("2","VBAT_SENSE")],"电压采样上臂")
add("R21","100kΩ 1%","0603",[("1","VBAT_SENSE"),("2","GND")],"电压采样下臂（1/3 分压）")
add("C21","10nF","0603",[("1","VBAT_SENSE"),("2","GND")],"")
for i in range(1,8):
    add(f"RL{i}","470Ω","0603",[("1",f"LED{i}"),("2",f"LED{i}_A")],f"LED{i} 限流")
    add(f"D{i}","LED（D1~D4 白/绿，D5~D7 红/橙）","0603",[("A",f"LED{i}_A"),("K","GND")],"阴极接 GND")
add("SW1","轻触按键","SMD-4P",[("1","KEY"),("2","GND")],"长按开关机/短按切档")
add("C22","100nF","0603",[("1","KEY"),("2","GND")],"按键去抖")
add("F2","自恢复保险 0.5A","1206",[("1","SYS"),("2","HV_IN")],"等离子支路保护")
add("HV1","等离子发生模块（输入 6~8.4V）","模块",[("VIN","HV_IN"),("GND","ION_D"),("HV","HV_OUT")],"输出高压按模块规格")
add("Q4","AO3400 N-MOS","SOT-23",[("D","ION_D"),("G","ION_EN"),("S","GND")],"等离子低边开关")
add("R22","10kΩ","0603",[("1","ION_EN"),("2","GND")],"Q4 栅极下拉（默认关）")
add("J4","发射极接口（碳刷）","焊盘",[("1","HV_OUT")],"高压区，爬电 ≥8mm")

# --- connections.csv ---
with open(os.path.join(OUT,"connections.csv"),"w",newline="",encoding="utf-8-sig") as f:
    w=csv.writer(f); w.writerow(["位号","型号/值","封装","引脚","网络","备注"])
    for ref,val,fp,pins,note in P:
        for pin,net in pins: w.writerow([ref,val,fp,pin,net,note])
# --- bom.csv ---
with open(os.path.join(OUT,"bom.csv"),"w",newline="",encoding="utf-8-sig") as f:
    w=csv.writer(f); w.writerow(["位号","型号/值","封装","备注"])
    for ref,val,fp,pins,note in P: w.writerow([ref,val,fp,note])
# --- netlist.net (Protel format) ---
nets={}
for ref,val,fp,pins,note in P:
    for pin,net in pins:
        if net!="NC": nets.setdefault(net,[]).append(f"{ref}-{pin}")
lines=[]
for ref,val,fp,pins,note in P:
    lines += ["[",ref,fp,val,"","","]"]
for net,nodes in sorted(nets.items()):
    lines.append("("); lines.append(net); lines += nodes; lines.append(")")
open(os.path.join(OUT,"netlist.net"),"w",encoding="utf-8").write("\n".join(lines)+"\n")
print(f"parts={len(P)} pins={sum(len(p[3]) for p in P)} nets={len(nets)}")
