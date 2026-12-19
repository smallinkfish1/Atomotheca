#!/usr/bin/env python3
# .dev/build_elements.py
# 第 32 天：生成 schema v2（118 个元素 + exceptions）。
# 第 33 天：切换完成后输出路径改为 assets/data/elements.json；1..36 的旧字段内联在
#           下面的 LEGACY_1_36 里（不再依赖旧 v1 文件，脚本仍可独立重跑）。
#
# 设计原则：
#   - Z / symbol / name_en / name_cn / period / group / block 由 Z 推导，不手写位置；
#   - 1..36 的 atomic_mass / neutron_count / cpk_color / common_ions 来自 LEGACY_1_36
#     （即原 v1 elements.json 的既有值，既有能力保留，D7）；
#   - 电负性 / 共价半径 / 范德华半径 / 常见氧化态来自公开表，写在下面的数据块里；
#     查不到的写 None（JSON 里是 null），不估算、不编造；
#   - 20 个例外补丁按 (n, l) 写；Lr 带 note（排布有争议，本轮采用 5f14 6d1 7s2）。
#
# 数据来源与取舍说明见 docs/data-sources.md。运行：
#   python3 .dev/build_elements.py

import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_PATH = os.path.join(ROOT, "assets", "data", "elements.json")

LEGACY_1_36 = {
    1: {
        "symbol": 'H', "name": 'Hydrogen', "nameZh": '氢',
        "atomicMass": 1.008, "neutronCount": 0,
        "cpkColor": [0.96, 0.96, 0.96],
        "commonIons": [{'charge': 1, 'radiusPm': 0, 'nameZh': '氢离子'}, {'charge': -1, 'radiusPm': 154, 'nameZh': '氢负离子'}],
    },
    2: {
        "symbol": 'He', "name": 'Helium', "nameZh": '氦',
        "atomicMass": 4.0026, "neutronCount": 2,
        "cpkColor": [0.85, 1.0, 1.0],
        "commonIons": [],
    },
    3: {
        "symbol": 'Li', "name": 'Lithium', "nameZh": '锂',
        "atomicMass": 6.94, "neutronCount": 4,
        "cpkColor": [0.8, 0.5, 1.0],
        "commonIons": [{'charge': 1, 'radiusPm': 76, 'nameZh': '锂离子'}],
    },
    4: {
        "symbol": 'Be', "name": 'Beryllium', "nameZh": '铍',
        "atomicMass": 9.0122, "neutronCount": 5,
        "cpkColor": [0.76, 1.0, 0.0],
        "commonIons": [{'charge': 2, 'radiusPm': 45, 'nameZh': '铍离子'}],
    },
    5: {
        "symbol": 'B', "name": 'Boron', "nameZh": '硼',
        "atomicMass": 10.81, "neutronCount": 6,
        "cpkColor": [1.0, 0.71, 0.71],
        "commonIons": [{'charge': 3, 'radiusPm': 27, 'nameZh': '硼离子'}],
    },
    6: {
        "symbol": 'C', "name": 'Carbon', "nameZh": '碳',
        "atomicMass": 12.011, "neutronCount": 6,
        "cpkColor": [0.56, 0.56, 0.56],
        "commonIons": [],
    },
    7: {
        "symbol": 'N', "name": 'Nitrogen', "nameZh": '氮',
        "atomicMass": 14.007, "neutronCount": 7,
        "cpkColor": [0.19, 0.31, 0.97],
        "commonIons": [{'charge': -3, 'radiusPm': 146, 'nameZh': '氮离子'}],
    },
    8: {
        "symbol": 'O', "name": 'Oxygen', "nameZh": '氧',
        "atomicMass": 15.999, "neutronCount": 8,
        "cpkColor": [1.0, 0.05, 0.05],
        "commonIons": [{'charge': -2, 'radiusPm': 140, 'nameZh': '氧离子'}],
    },
    9: {
        "symbol": 'F', "name": 'Fluorine', "nameZh": '氟',
        "atomicMass": 18.998, "neutronCount": 10,
        "cpkColor": [0.56, 0.88, 0.31],
        "commonIons": [{'charge': -1, 'radiusPm': 133, 'nameZh': '氟离子'}],
    },
    10: {
        "symbol": 'Ne', "name": 'Neon', "nameZh": '氖',
        "atomicMass": 20.18, "neutronCount": 10,
        "cpkColor": [0.7, 0.89, 0.96],
        "commonIons": [],
    },
    11: {
        "symbol": 'Na', "name": 'Sodium', "nameZh": '钠',
        "atomicMass": 22.99, "neutronCount": 12,
        "cpkColor": [0.67, 0.36, 0.95],
        "commonIons": [{'charge': 1, 'radiusPm': 102, 'nameZh': '钠离子'}],
    },
    12: {
        "symbol": 'Mg', "name": 'Magnesium', "nameZh": '镁',
        "atomicMass": 24.305, "neutronCount": 12,
        "cpkColor": [0.54, 1.0, 0.0],
        "commonIons": [{'charge': 2, 'radiusPm': 72, 'nameZh': '镁离子'}],
    },
    13: {
        "symbol": 'Al', "name": 'Aluminium', "nameZh": '铝',
        "atomicMass": 26.982, "neutronCount": 14,
        "cpkColor": [0.75, 0.65, 0.65],
        "commonIons": [{'charge': 3, 'radiusPm': 53.5, 'nameZh': '铝离子'}],
    },
    14: {
        "symbol": 'Si', "name": 'Silicon', "nameZh": '硅',
        "atomicMass": 28.085, "neutronCount": 14,
        "cpkColor": [0.94, 0.78, 0.63],
        "commonIons": [{'charge': 4, 'radiusPm': 40, 'nameZh': '硅离子'}],
    },
    15: {
        "symbol": 'P', "name": 'Phosphorus', "nameZh": '磷',
        "atomicMass": 30.974, "neutronCount": 16,
        "cpkColor": [1.0, 0.5, 0.0],
        "commonIons": [{'charge': -3, 'radiusPm': 212, 'nameZh': '磷离子'}],
    },
    16: {
        "symbol": 'S', "name": 'Sulfur', "nameZh": '硫',
        "atomicMass": 32.06, "neutronCount": 16,
        "cpkColor": [1.0, 0.78, 0.2],
        "commonIons": [{'charge': -2, 'radiusPm': 184, 'nameZh': '硫离子'}],
    },
    17: {
        "symbol": 'Cl', "name": 'Chlorine', "nameZh": '氯',
        "atomicMass": 35.45, "neutronCount": 18,
        "cpkColor": [0.2, 0.9, 0.2],
        "commonIons": [{'charge': -1, 'radiusPm': 181, 'nameZh': '氯离子'}],
    },
    18: {
        "symbol": 'Ar', "name": 'Argon', "nameZh": '氩',
        "atomicMass": 39.948, "neutronCount": 22,
        "cpkColor": [0.5, 0.82, 0.89],
        "commonIons": [],
    },
    19: {
        "symbol": 'K', "name": 'Potassium', "nameZh": '钾',
        "atomicMass": 39.098, "neutronCount": 20,
        "cpkColor": [0.56, 0.25, 0.83],
        "commonIons": [{'charge': 1, 'radiusPm': 138, 'nameZh': '钾离子'}],
    },
    20: {
        "symbol": 'Ca', "name": 'Calcium', "nameZh": '钙',
        "atomicMass": 40.078, "neutronCount": 20,
        "cpkColor": [0.24, 1.0, 0.0],
        "commonIons": [{'charge': 2, 'radiusPm': 100, 'nameZh': '钙离子'}],
    },
    21: {
        "symbol": 'Sc', "name": 'Scandium', "nameZh": '钪',
        "atomicMass": 44.956, "neutronCount": 24,
        "cpkColor": [0.9, 0.9, 0.9],
        "commonIons": [{'charge': 3, 'radiusPm': 74.5, 'nameZh': '钪离子'}],
    },
    22: {
        "symbol": 'Ti', "name": 'Titanium', "nameZh": '钛',
        "atomicMass": 47.867, "neutronCount": 26,
        "cpkColor": [0.75, 0.76, 0.78],
        "commonIons": [{'charge': 3, 'radiusPm': 67, 'nameZh': '钛离子(Ⅲ)'}, {'charge': 4, 'radiusPm': 60.5, 'nameZh': '钛离子(Ⅳ)'}],
    },
    23: {
        "symbol": 'V', "name": 'Vanadium', "nameZh": '钒',
        "atomicMass": 50.942, "neutronCount": 28,
        "cpkColor": [0.65, 0.65, 0.67],
        "commonIons": [{'charge': 3, 'radiusPm': 64, 'nameZh': '钒离子(Ⅲ)'}, {'charge': 5, 'radiusPm': 54, 'nameZh': '钒离子(Ⅴ)'}],
    },
    24: {
        "symbol": 'Cr', "name": 'Chromium', "nameZh": '铬',
        "atomicMass": 51.996, "neutronCount": 28,
        "cpkColor": [0.54, 0.6, 0.78],
        "commonIons": [{'charge': 3, 'radiusPm': 61.5, 'nameZh': '铬离子(Ⅲ)'}, {'charge': 6, 'radiusPm': 0, 'nameZh': '铬离子(Ⅵ)'}],
    },
    25: {
        "symbol": 'Mn', "name": 'Manganese', "nameZh": '锰',
        "atomicMass": 54.938, "neutronCount": 30,
        "cpkColor": [0.61, 0.48, 0.78],
        "commonIons": [{'charge': 2, 'radiusPm': 83, 'nameZh': '锰离子(Ⅱ)'}, {'charge': 7, 'radiusPm': 0, 'nameZh': '锰离子(Ⅶ)'}],
    },
    26: {
        "symbol": 'Fe', "name": 'Iron', "nameZh": '铁',
        "atomicMass": 55.845, "neutronCount": 30,
        "cpkColor": [0.88, 0.4, 0.2],
        "commonIons": [{'charge': 2, 'radiusPm': 78, 'nameZh': '亚铁离子'}, {'charge': 3, 'radiusPm': 64.5, 'nameZh': '铁离子'}],
    },
    27: {
        "symbol": 'Co', "name": 'Cobalt', "nameZh": '钴',
        "atomicMass": 58.933, "neutronCount": 32,
        "cpkColor": [0.94, 0.56, 0.63],
        "commonIons": [{'charge': 2, 'radiusPm': 74.5, 'nameZh': '钴离子(Ⅱ)'}, {'charge': 3, 'radiusPm': 61, 'nameZh': '钴离子(Ⅲ)'}],
    },
    28: {
        "symbol": 'Ni', "name": 'Nickel', "nameZh": '镍',
        "atomicMass": 58.693, "neutronCount": 30,
        "cpkColor": [0.31, 0.82, 0.31],
        "commonIons": [{'charge': 2, 'radiusPm': 69, 'nameZh': '镍离子'}],
    },
    29: {
        "symbol": 'Cu', "name": 'Copper', "nameZh": '铜',
        "atomicMass": 63.546, "neutronCount": 34,
        "cpkColor": [0.78, 0.5, 0.2],
        "commonIons": [{'charge': 1, 'radiusPm': 77, 'nameZh': '亚铜离子'}, {'charge': 2, 'radiusPm': 73, 'nameZh': '铜离子'}],
    },
    30: {
        "symbol": 'Zn', "name": 'Zinc', "nameZh": '锌',
        "atomicMass": 65.38, "neutronCount": 34,
        "cpkColor": [0.49, 0.5, 0.69],
        "commonIons": [{'charge': 2, 'radiusPm': 74, 'nameZh': '锌离子'}],
    },
    31: {
        "symbol": 'Ga', "name": 'Gallium', "nameZh": '镓',
        "atomicMass": 69.723, "neutronCount": 38,
        "cpkColor": [0.76, 0.56, 0.56],
        "commonIons": [{'charge': 3, 'radiusPm': 62, 'nameZh': '镓离子'}],
    },
    32: {
        "symbol": 'Ge', "name": 'Germanium', "nameZh": '锗',
        "atomicMass": 72.63, "neutronCount": 42,
        "cpkColor": [0.4, 0.56, 0.56],
        "commonIons": [{'charge': 4, 'radiusPm': 53, 'nameZh': '锗离子'}],
    },
    33: {
        "symbol": 'As', "name": 'Arsenic', "nameZh": '砷',
        "atomicMass": 74.922, "neutronCount": 42,
        "cpkColor": [0.74, 0.5, 0.89],
        "commonIons": [{'charge': -3, 'radiusPm': 222, 'nameZh': '砷离子'}, {'charge': 3, 'radiusPm': 0, 'nameZh': '砷离子(Ⅲ)'}, {'charge': 5, 'radiusPm': 46, 'nameZh': '砷离子(Ⅴ)'}],
    },
    34: {
        "symbol": 'Se', "name": 'Selenium', "nameZh": '硒',
        "atomicMass": 78.971, "neutronCount": 46,
        "cpkColor": [1.0, 0.63, 0.0],
        "commonIons": [{'charge': -2, 'radiusPm': 198, 'nameZh': '硒离子'}, {'charge': 4, 'radiusPm': 50, 'nameZh': '硒离子(Ⅳ)'}, {'charge': 6, 'radiusPm': 0, 'nameZh': '硒离子(Ⅵ)'}],
    },
    35: {
        "symbol": 'Br', "name": 'Bromine', "nameZh": '溴',
        "atomicMass": 79.904, "neutronCount": 44,
        "cpkColor": [0.65, 0.16, 0.16],
        "commonIons": [{'charge': -1, 'radiusPm': 196, 'nameZh': '溴离子'}],
    },
    36: {
        "symbol": 'Kr', "name": 'Krypton', "nameZh": '氪',
        "atomicMass": 83.798, "neutronCount": 48,
        "cpkColor": [0.36, 0.72, 0.82],
        "commonIons": [],
    },
}

# ============================================================
# 1. 元素顺序（Z = 1..118）
# ============================================================
SYMBOLS = [
    "H", "He", "Li", "Be", "B", "C", "N", "O", "F", "Ne",
    "Na", "Mg", "Al", "Si", "P", "S", "Cl", "Ar", "K", "Ca",
    "Sc", "Ti", "V", "Cr", "Mn", "Fe", "Co", "Ni", "Cu", "Zn",
    "Ga", "Ge", "As", "Se", "Br", "Kr", "Rb", "Sr", "Y", "Zr",
    "Nb", "Mo", "Tc", "Ru", "Rh", "Pd", "Ag", "Cd", "In", "Sn",
    "Sb", "Te", "I", "Xe", "Cs", "Ba", "La", "Ce", "Pr", "Nd",
    "Pm", "Sm", "Eu", "Gd", "Tb", "Dy", "Ho", "Er", "Tm", "Yb",
    "Lu", "Hf", "Ta", "W", "Re", "Os", "Ir", "Pt", "Au", "Hg",
    "Tl", "Pb", "Bi", "Po", "At", "Rn", "Fr", "Ra", "Ac", "Th",
    "Pa", "U", "Np", "Pu", "Am", "Cm", "Bk", "Cf", "Es", "Fm",
    "Md", "No", "Lr", "Rf", "Db", "Sg", "Bh", "Hs", "Mt", "Ds",
    "Rg", "Cn", "Nh", "Fl", "Mc", "Lv", "Ts", "Og",
]

# 37..118 的英文名与中文名（1..36 用旧 elements.json 里的既有拼写，保持兼容）
NAMES_EN_NEW = [
    "Rubidium", "Strontium", "Yttrium", "Zirconium", "Niobium",
    "Molybdenum", "Technetium", "Ruthenium", "Rhodium", "Palladium",
    "Silver", "Cadmium", "Indium", "Tin", "Antimony",
    "Tellurium", "Iodine", "Xenon", "Caesium", "Barium",
    "Lanthanum", "Cerium", "Praseodymium", "Neodymium", "Promethium",
    "Samarium", "Europium", "Gadolinium", "Terbium", "Dysprosium",
    "Holmium", "Erbium", "Thulium", "Ytterbium", "Lutetium",
    "Hafnium", "Tantalum", "Tungsten", "Rhenium", "Osmium",
    "Iridium", "Platinum", "Gold", "Mercury", "Thallium",
    "Lead", "Bismuth", "Polonium", "Astatine", "Radon",
    "Francium", "Radium", "Actinium", "Thorium", "Protactinium",
    "Uranium", "Neptunium", "Plutonium", "Americium", "Curium",
    "Berkelium", "Californium", "Einsteinium", "Fermium", "Mendelevium",
    "Nobelium", "Lawrencium", "Rutherfordium", "Dubnium", "Seaborgium",
    "Bohrium", "Hassium", "Meitnerium", "Darmstadtium", "Roentgenium",
    "Copernicium", "Nihonium", "Flerovium", "Moscovium", "Livermorium",
    "Tennessine", "Oganesson",
]

NAMES_CN_NEW = [
    "铷", "锶", "钇", "锆", "铌", "钼", "锝", "钌", "铑", "钯",
    "银", "镉", "铟", "锡", "锑", "碲", "碘", "氙", "铯", "钡",
    "镧", "铈", "镨", "钕", "钷", "钐", "铕", "钆", "铽", "镝",
    "钬", "铒", "铥", "镱", "镥", "铪", "钽", "钨", "铼", "锇",
    "铱", "铂", "金", "汞", "铊", "铅", "铋", "钋", "砹", "氡",
    "钫", "镭", "锕", "钍", "镤", "铀", "镎", "钚", "镅", "锔",
    "锫", "锎", "锿", "镄", "钔", "锘", "铹", "𬬻", "𬭊", "𬭳",
    "𬭛", "𬭶", "鿏", "𫟼", "𬬭", "鿔", "鿭", "𫓧", "镆", "𫟷",
    "鿬", "鿫",
]

# 37..118 的原子量（IUPAC 2021 标准原子量；无标准原子量的用最长寿同位素质量数）
MASS_NEW = [
    85.468, 87.62, 88.906, 91.224, 92.906,
    95.95, 98.0, 101.07, 102.91, 106.42,
    107.87, 112.41, 114.82, 118.71, 121.76,
    127.60, 126.90, 131.29, 132.91, 137.33,
    138.91, 140.12, 140.91, 144.24, 145.0,
    150.36, 151.96, 157.25, 158.93, 162.50,
    164.93, 167.26, 168.93, 173.05, 174.97,
    178.49, 180.95, 183.84, 186.21, 190.23,
    192.22, 195.08, 196.97, 200.59, 204.38,
    207.2, 208.98, 209.0, 210.0, 222.0,
    223.0, 226.0, 227.0, 232.04, 231.04,
    238.03, 237.0, 244.0, 243.0, 247.0,
    247.0, 251.0, 252.0, 257.0, 258.0,
    259.0, 266.0, 267.0, 268.0, 269.0,
    270.0, 269.0, 278.0, 281.0, 282.0,
    285.0, 286.0, 289.0, 290.0, 293.0,
    294.0, 294.0,
]

# 37..118 的中子数 = 最常见/最长寿同位素质量数 - Z
NEUTRON_NEW = [
    48, 50, 50, 50, 51, 56, 55, 58, 58, 60,
    60, 66, 66, 70, 70, 78, 74, 78, 78, 82,
    82, 82, 82, 82, 84, 90, 90, 94, 94, 98,
    98, 98, 100, 100, 100, 108, 108, 110, 112, 116,
    116, 117, 118, 122, 124, 126, 126, 125, 125, 136,
    136, 138, 138, 142, 140, 146, 144, 150, 148, 151,
    150, 155, 153, 157, 155, 157, 163, 163, 163, 163,
    163, 161, 169, 171, 171, 173, 173, 175, 175, 177,
    177, 176,
]

# 37..118 的 cpk_color（Jmol 元素配色近似值；仅用于显示，非物性数据）
CPK_NEW = [
    (0.44, 0.18, 0.69), (0.00, 1.00, 0.00), (0.58, 1.00, 1.00), (0.58, 0.88, 0.88), (0.45, 0.76, 0.79),
    (0.33, 0.71, 0.71), (0.23, 0.62, 0.62), (0.14, 0.56, 0.56), (0.04, 0.49, 0.55), (0.00, 0.41, 0.52),
    (0.75, 0.75, 0.75), (1.00, 0.85, 0.56), (0.65, 0.46, 0.45), (0.40, 0.50, 0.50), (0.62, 0.39, 0.71),
    (0.83, 0.48, 0.00), (0.58, 0.00, 0.58), (0.26, 0.62, 0.69), (0.34, 0.09, 0.56), (0.00, 0.79, 0.00),
    (0.44, 0.83, 1.00), (1.00, 1.00, 0.78), (0.85, 1.00, 0.78), (0.78, 1.00, 0.78), (0.64, 1.00, 0.78),
    (0.56, 1.00, 0.78), (0.38, 1.00, 0.78), (0.27, 1.00, 0.78), (0.19, 1.00, 0.78), (0.12, 1.00, 0.78),
    (0.00, 1.00, 0.61), (0.00, 0.90, 0.46), (0.00, 0.83, 0.32), (0.00, 0.75, 0.22), (0.00, 0.67, 0.14),
    (0.30, 0.76, 1.00), (0.30, 0.65, 1.00), (0.13, 0.58, 0.84), (0.15, 0.49, 0.67), (0.15, 0.40, 0.59),
    (0.09, 0.33, 0.53), (0.82, 0.82, 0.88), (1.00, 0.82, 0.14), (0.72, 0.72, 0.82), (0.65, 0.33, 0.30),
    (0.34, 0.35, 0.38), (0.62, 0.31, 0.71), (0.67, 0.36, 0.00), (0.46, 0.31, 0.27), (0.26, 0.51, 0.59),
    (0.26, 0.00, 0.40), (0.00, 0.49, 0.00), (0.44, 0.67, 0.98), (0.00, 0.73, 1.00), (0.00, 0.63, 1.00),
    (0.00, 0.56, 1.00), (0.00, 0.50, 1.00), (0.00, 0.42, 1.00), (0.33, 0.36, 0.95), (0.47, 0.36, 0.89),
    (0.54, 0.31, 0.89), (0.63, 0.21, 0.83), (0.70, 0.12, 0.83), (0.70, 0.12, 0.73), (0.70, 0.05, 0.65),
    (0.74, 0.05, 0.53), (0.78, 0.00, 0.40), (0.80, 0.00, 0.35), (0.82, 0.00, 0.31), (0.85, 0.00, 0.27),
    (0.88, 0.00, 0.22), (0.90, 0.00, 0.18), (0.92, 0.00, 0.15), (0.92, 0.00, 0.15), (0.92, 0.00, 0.15),
    (0.92, 0.00, 0.15), (0.92, 0.00, 0.15), (0.92, 0.00, 0.15), (0.92, 0.00, 0.15), (0.92, 0.00, 0.15),
    (0.92, 0.00, 0.15), (0.92, 0.00, 0.15),
]

# ============================================================
# 2. 1..118 的新增字段（None = 缺失，JSON 写 null）
# ============================================================
# Pauling 电负性（CRC Handbook / Wikipedia 数据表）；He、Ne、Ar 无 Pauling 值，104+ 未知
ELECTRONEGATIVITY = [
    2.20, None, 0.98, 1.57, 2.04, 2.55, 3.04, 3.44, 3.98, None,
    0.93, 1.31, 1.61, 1.90, 2.19, 2.58, 3.16, None, 0.82, 1.00,
    1.36, 1.54, 1.63, 1.66, 1.55, 1.83, 1.88, 1.91, 1.90, 1.65,
    1.81, 2.01, 2.18, 2.55, 2.96, 3.00, 0.82, 0.95, 1.22, 1.33,
    1.60, 2.16, 1.90, 2.20, 2.28, 2.20, 1.93, 1.69, 1.78, 1.96,
    2.05, 2.10, 2.66, 2.60, 0.79, 0.89, 1.10, 1.12, 1.13, 1.14,
    1.13, 1.17, 1.20, 1.20, 1.10, 1.22, 1.23, 1.24, 1.25, 1.10,
    1.27, 1.30, 1.50, 2.36, 1.90, 2.20, 2.20, 2.28, 2.54, 2.00,
    1.62, 2.33, 2.02, 2.00, 2.20, 2.20, 0.70, 0.90, 1.10, 1.30,
    1.50, 1.38, 1.36, 1.28, 1.13, 1.28, 1.30, 1.30, 1.30, 1.30,
    1.30, 1.30, 1.30, None, None, None, None, None, None, None,
    None, None, None, None, None, None, None, None,
]

# 共价半径（Cordero et al. 2008, Dalton Trans., 2832；Å）；97+ 无表值写 None
COVALENT_RADIUS = [
    0.31, 0.28, 1.28, 0.96, 0.84, 0.76, 0.71, 0.66, 0.57, 0.58,
    1.66, 1.41, 1.21, 1.11, 1.07, 1.05, 1.02, 1.06, 2.03, 1.76,
    1.70, 1.60, 1.53, 1.39, 1.39, 1.32, 1.26, 1.24, 1.32, 1.22,
    1.22, 1.20, 1.19, 1.20, 1.20, 1.16, 2.20, 1.95, 1.90, 1.75,
    1.64, 1.54, 1.47, 1.46, 1.42, 1.39, 1.45, 1.44, 1.42, 1.39,
    1.39, 1.38, 1.39, 1.40, 2.44, 2.15, 2.07, 2.04, 2.03, 2.01,
    1.99, 1.98, 1.98, 1.96, 1.94, 1.92, 1.92, 1.89, 1.90, 1.87,
    1.87, 1.75, 1.70, 1.62, 1.51, 1.44, 1.41, 1.36, 1.36, 1.32,
    1.45, 1.46, 1.48, 1.40, 1.50, 1.50, 2.60, 2.21, 2.15, 2.06,
    2.00, 1.96, 1.90, 1.87, 1.80, 1.69, None, None, None, None,
    None, None, None, None, None, None, None, None, None, None,
    None, None, None, None, None, None, None, None,
]

# 范德华半径（Bondi 1964 / Alvarez 2013, Dalton Trans., Å）；镧系/锕系及超重无公认值写 None
VDW_RADIUS = [
    1.20, 1.40, 1.82, 1.53, 1.92, 1.70, 1.55, 1.52, 1.47, 1.54,
    2.27, 1.73, 1.84, 2.10, 1.80, 1.80, 1.75, 1.88, 2.75, 2.31,
    2.11, 2.00, 2.00, 2.04, 2.00, 2.04, 2.00, 1.63, 1.96, 1.39,
    1.87, 2.11, 1.85, 1.90, 1.85, 2.02, 3.03, 2.49, 2.40, 2.30,
    2.15, 2.10, 2.05, 2.05, 2.00, 1.63, 1.72, 1.58, 1.93, 2.17,
    2.06, 2.06, 1.98, 2.16, 3.43, 2.68, None, None, None, None,
    None, None, None, None, None, None, None, None, None, None,
    None, None, 2.20, 2.10, 2.05, 2.00, 2.00, 1.75, 1.66, 1.55,
    1.96, 2.02, 2.07, 1.97, 2.02, 2.20, None, None, None, None,
    None, None, None, None, None, None, None, None, None, None,
    None, None, None, None, None, None, None, None, None, None,
    None, None, None, None, None, None, None, None,
]

# 常见氧化态（升序去重，不含 0；来源：CRC / Greenwood & Earnshaw 常见价态表）
OXIDATION_STATES = [
    [-1, 1], [], [1], [2], [3],
    [-4, 4], [-3, 3, 5], [-2, -1], [-1], [],
    [1], [2], [3], [-4, 4], [-3, 3, 5],
    [-2, 2, 4, 6], [-1, 1, 3, 5, 7], [], [1], [2],
    [3], [2, 3, 4], [2, 3, 4, 5], [2, 3, 6], [2, 3, 4, 6, 7],
    [2, 3], [2, 3], [2, 3], [1, 2], [2],
    [3], [-4, 2, 4], [-3, 3, 5], [-2, 2, 4, 6], [-1, 1, 3, 5, 7],
    [2], [1], [2], [3], [4],
    [3, 5], [4, 6], [4, 7], [3, 4], [3],
    [2, 4], [1], [2], [3], [2, 4],
    [3, 5], [-2, 4, 6], [-1, 1, 5, 7], [2, 4, 6, 8], [1],
    [2], [3], [3, 4], [3], [3],
    [3], [2, 3], [2, 3], [3], [3],
    [3], [3], [3], [2, 3], [2, 3],
    [3], [4], [5], [4, 6], [4, 7],
    [3, 4], [3, 4], [2, 4], [1, 3], [1, 2],
    [1, 3], [2, 4], [3, 5], [-2, 2, 4], [-1, 1],
    [2], [1], [2], [3], [4],
    [4, 5], [4, 6], [4, 5], [3, 4, 5, 6], [3, 4],
    [3], [3, 4], [3], [3], [3],
    [2, 3], [2, 3], [3], [4], [5],
    [6], [7], [8], [], [],
    [], [2], [], [2], [],
    [], [], [],
]

# ============================================================
# 3. 周期 / 族 / 区（全部由 Z 推导，不手写位置表）
# ============================================================
PERIOD_RANGES = [(1, 2), (3, 10), (11, 18), (19, 36), (37, 54), (55, 86), (87, 118)]


def period_of(z):
    for idx, (lo, hi) in enumerate(PERIOD_RANGES, start=1):
        if lo <= z <= hi:
            return idx
    raise ValueError(f"Z out of range: {z}")


def group_block_of(z):
    """返回 (group, block)。f 区两行按约定填 group=3（占位，布局按 Z 判定）。"""
    period = period_of(z)
    if period == 1:
        return (1, "s") if z == 1 else (18, "s")
    if period in (2, 3):
        start = 8 * period - 13          # period 2 -> 3, period 3 -> 11
        if z == start or z == start + 1:
            return z - start + 1, "s"    # 第 1/2 列
        return z - start + 11, "p"       # 13..18
    if period in (6, 7):
        if 57 <= z <= 71 or 89 <= z <= 103:
            return 3, "f"
        if period == 6:
            if z == 55:
                return 1, "s"
            if z == 56:
                return 2, "s"
            if z == 72:
                return 4, "d"
            if 73 <= z <= 80:
                return z - 68, "d"
            return z - 68, "p"  # 81..86 -> 13..18
        else:
            if z == 87:
                return 1, "s"
            if z == 88:
                return 2, "s"
            if z == 104:
                return 4, "d"
            if 105 <= z <= 112:
                return z - 100, "d"
            return z - 100, "p"  # 113..118 -> 13..18
    # period 4 / 5
    s_start = 19 if period == 4 else 37
    if z == s_start:
        return 1, "s"
    if z == s_start + 1:
        return 2, "s"
    if z <= s_start + 11:
        return z - s_start + 1, "d"  # 21..30 -> 3..12 (period 4), 39..48 (period 5)
    return z - s_start + 1, "p"      # 31..36 -> 13..18, 49..54 -> 13..18


# ============================================================
# 4. 例外补丁（20 个；Lr 带 note）
# ============================================================
EXCEPTIONS = {
    "24": [{"n": 3, "l": 2, "electrons": 5}, {"n": 4, "l": 0, "electrons": 1}],          # Cr 3d5 4s1
    "29": [{"n": 3, "l": 2, "electrons": 10}, {"n": 4, "l": 0, "electrons": 1}],         # Cu 3d10 4s1
    "41": [{"n": 4, "l": 2, "electrons": 4}, {"n": 5, "l": 0, "electrons": 1}],          # Nb 4d4 5s1
    "42": [{"n": 4, "l": 2, "electrons": 5}, {"n": 5, "l": 0, "electrons": 1}],          # Mo 4d5 5s1
    "44": [{"n": 4, "l": 2, "electrons": 7}, {"n": 5, "l": 0, "electrons": 1}],          # Ru 4d7 5s1
    "45": [{"n": 4, "l": 2, "electrons": 8}, {"n": 5, "l": 0, "electrons": 1}],          # Rh 4d8 5s1
    "46": [{"n": 4, "l": 2, "electrons": 10}, {"n": 5, "l": 0, "electrons": 0}],         # Pd 4d10
    "47": [{"n": 4, "l": 2, "electrons": 10}, {"n": 5, "l": 0, "electrons": 1}],         # Ag 4d10 5s1
    "57": [{"n": 4, "l": 3, "electrons": 0}, {"n": 5, "l": 2, "electrons": 1}],          # La 5d1 6s2
    "58": [{"n": 4, "l": 3, "electrons": 1}, {"n": 5, "l": 2, "electrons": 1}],          # Ce 4f1 5d1 6s2
    "64": [{"n": 4, "l": 3, "electrons": 7}, {"n": 5, "l": 2, "electrons": 1}],          # Gd 4f7 5d1 6s2
    "78": [{"n": 5, "l": 2, "electrons": 9}, {"n": 6, "l": 0, "electrons": 1}],          # Pt 4f14 5d9 6s1
    "79": [{"n": 5, "l": 2, "electrons": 10}, {"n": 6, "l": 0, "electrons": 1}],         # Au 4f14 5d10 6s1
    "89": [{"n": 5, "l": 3, "electrons": 0}, {"n": 6, "l": 2, "electrons": 1}],          # Ac 6d1 7s2
    "90": [{"n": 5, "l": 3, "electrons": 0}, {"n": 6, "l": 2, "electrons": 2}],          # Th 6d2 7s2
    "91": [{"n": 5, "l": 3, "electrons": 2}, {"n": 6, "l": 2, "electrons": 1}],          # Pa 5f2 6d1 7s2
    "92": [{"n": 5, "l": 3, "electrons": 3}, {"n": 6, "l": 2, "electrons": 1}],          # U 5f3 6d1 7s2
    "93": [{"n": 5, "l": 3, "electrons": 4}, {"n": 6, "l": 2, "electrons": 1}],          # Np 5f4 6d1 7s2
    "96": [{"n": 5, "l": 3, "electrons": 7}, {"n": 6, "l": 2, "electrons": 1}],          # Cm 5f7 6d1 7s2
    "103": [{"n": 6, "l": 2, "electrons": 1,
             "note": "Adopted 5f14 6d1 7s2 for Lr; alternative 5f14 7s2 7p1 exists in literature"}],
}


def main():
    assert len(SYMBOLS) == 118
    assert len(NAMES_EN_NEW) == 82 and len(NAMES_CN_NEW) == 82
    assert len(MASS_NEW) == 82 and len(NEUTRON_NEW) == 82 and len(CPK_NEW) == 82
    for name, arr in [("ELECTRONEGATIVITY", ELECTRONEGATIVITY),
                      ("COVALENT_RADIUS", COVALENT_RADIUS),
                      ("VDW_RADIUS", VDW_RADIUS),
                      ("OXIDATION_STATES", OXIDATION_STATES)]:
        assert len(arr) == 118, (name, len(arr))

    elements = []
    for z in range(1, 119):
        symbol = SYMBOLS[z - 1]
        period = period_of(z)
        group, block = group_block_of(z)
        if z <= 36:
            o = LEGACY_1_36[z]
            assert o["symbol"] == symbol
            name_en = o["name"]
            name_cn = o["nameZh"]
            atomic_mass = o["atomicMass"]
            neutron_count = o["neutronCount"]
            cpk = o["cpkColor"]
            ions = [{"charge": i["charge"], "radius_pm": i["radiusPm"], "name_zh": i["nameZh"]}
                    for i in o["commonIons"]]
        else:
            i = z - 37
            name_en = NAMES_EN_NEW[i]
            name_cn = NAMES_CN_NEW[i]
            atomic_mass = MASS_NEW[i]
            neutron_count = NEUTRON_NEW[i]
            cpk = list(CPK_NEW[i])
            ions = []

        ox = OXIDATION_STATES[z - 1]
        assert ox == sorted(set(ox)), (symbol, ox)
        assert all(-8 <= x <= 8 and x != 0 for x in ox), (symbol, ox)
        en = ELECTRONEGATIVITY[z - 1]
        cov = COVALENT_RADIUS[z - 1]
        vdw = VDW_RADIUS[z - 1]
        assert en is None or 0 < en < 5
        assert cov is None or 0 < cov < 3
        assert vdw is None or 0 < vdw < 4
        assert len(cpk) == 3 and all(0.0 <= c <= 1.0 for c in cpk)

        elements.append({
            "Z": z,
            "symbol": symbol,
            "name_en": name_en,
            "name_cn": name_cn,
            "period": period,
            "group": group,
            "block": block,
            "atomic_mass": atomic_mass,
            "neutron_count": neutron_count,
            "cpk_color": [round(float(c), 6) for c in cpk],
            "electronegativity": en,
            "covalent_radius": cov,
            "vdw_radius": vdw,
            "common_oxidation_states": ox,
            "common_ions": ions,
        })

    # exceptions 校验
    for key, patches in EXCEPTIONS.items():
        z = int(key)
        assert 1 <= z <= 118 and SYMBOLS[z - 1] in SYMBOLS
        seen = set()
        for p in patches:
            assert 1 <= p["n"] <= 7
            assert 0 <= p["l"] < min(p["n"], 4)
            assert 0 <= p["electrons"] <= 2 * (2 * p["l"] + 1)
            assert (p["n"], p["l"]) not in seen
            seen.add((p["n"], p["l"]))
    assert len(EXCEPTIONS) == 20

    doc = {
        "_comment": "Atomotheca elements schema v2 (118 elements, generated by .dev/build_elements.py; do not edit by hand). Sources: docs/data-sources.md.",
        "schemaVersion": 2,
        "elements": elements,
        "exceptions": EXCEPTIONS,
    }
    with open(OUT_PATH, "w", encoding="utf-8") as f:
        json.dump(doc, f, ensure_ascii=False, indent=2)
        f.write("\n")
    print(f"wrote {os.path.relpath(OUT_PATH, ROOT)}: {len(elements)} elements, "
          f"{len(EXCEPTIONS)} exception entries")


if __name__ == "__main__":
    sys.exit(main())
