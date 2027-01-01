#!/usr/bin/env python3
"""生成 GTNH 2.9.0 (GT5U 5.09.54.265) 与 GTM (GTCEu 1.20.1) 两套元素形态数据。

输入为两份上游源码快照的本地缓存：
  /tmp/mi265                  MaterialsInit.java (GT5U 5.09.54.265)
  /tmp/ElementMaterials.java  ElementMaterials.java (GTM 1.20.1 分支)
参考：/workspace/element-palettes/gt_element_colors.json（GTM 118 元素主色）
"""
import colorsys
import hashlib
import json
import re
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
BASE = HERE.parent

SYMBOLS = (
    "H He Li Be B C N O F Ne Na Mg Al Si P S Cl Ar K Ca Sc Ti V Cr Mn Fe Co Ni Cu Zn "
    "Ga Ge As Se Br Kr Rb Sr Y Zr Nb Mo Tc Ru Rh Pd Ag Cd In Sn Sb Te I Xe Cs Ba La Ce "
    "Pr Nd Pm Sm Eu Gd Tb Dy Ho Er Tm Yb Lu Hf Ta W Re Os Ir Pt Au Hg Tl Pb Bi Po At Rn "
    "Fr Ra Ac Th Pa U Np Pu Am Cm Bk Cf Es Fm Md No Lr Rf Db Sg Bh Hs Mt Ds Rg Cn Nh Fl "
    "Mc Lv Ts Og"
).split()
assert len(SYMBOLS) == 118
Z_OF = {s: i + 1 for i, s in enumerate(SYMBOLS)}

GT5_SOURCE = {
    "repo": "https://github.com/GTNewHorizons/GT5-Unofficial",
    "tag": "5.09.54.265",
    "file": "src/main/java/gregtech/loaders/materials/MaterialsInit.java",
    "file_sha256": "2db9eec4174b6ccb1a08bf4faba23ecd93e393a3cadbcebe2977c69caba41f43",
    "lang_file_sha256": "07b6292001e77d957bec407dc3f0273ed3659cb6b5274a16154daf98e7fad7e1",
    "pack": "GTNH 2.9.0",
}
GTM_SOURCE = {
    "repo": "https://github.com/GregTechCEu/GregTech-Modern",
    "ref": "1.20.1",
    "file": "src/main/java/com/gregtechceu/gtceu/common/data/materials/ElementMaterials.java",
    "file_sha256": "0cd8ceb1a63f30efadef9a4e98637f81cd72efdee22433d8c36318ac7c4a61a3",
    "pack": "GTM / GTCEu Modern 1.20.1",
}

FORM_ZH = {
    "ingot": "锭",
    "dust": "粉末",
    "cell": "流体单元",
    "plasma": "等离子体",
    "gas": "气体",
    "liquid": "液体",
    "fluid": "流体",
    "gem": "宝石",
    "ore": "矿石",
    "none": "无形态",
    "swatch": "色块",
}


def lift_hex(hex_color: str, min_l: float = 0.42) -> str:
    """暗色背景可读性提亮：只抬 HSL 的 L，色相/饱和度不变。"""
    r, g, b = (int(hex_color[i:i + 2], 16) / 255 for i in (1, 3, 5))
    h, l, s = colorsys.rgb_to_hls(r, g, b)
    if l < min_l:
        l = min_l
    r, g, b = colorsys.hls_to_rgb(h, l, s)
    return "#%02x%02x%02x" % (round(r * 255), round(g * 255), round(b * 255))


def parse_gt5(text: str):
    """返回 {symbol: record}，仅 GTNH 注册了元素材料的真实元素。"""
    body = re.search(r"private static void loadElements\(\) \{(.*?)\n    \}", text, re.S).group(1)
    defs = {
        m.group(1): m.group(2)
        for m in re.finditer(r"private static Materials (load\w+)\(\) \{(.*?)\n    \}", text, re.S)
    }
    lines = re.findall(r"Materials\.(\w+)\s*=\s*(load\w+)\(\);", body)
    out = {}
    for mat, meth in lines:
        b = defs.get(meth, "")
        em = re.search(r"\.setElement\(Element\.(\w+)\)", b)
        if not em or em.group(1) not in Z_OF:
            continue
        sym = em.group(1)
        col = re.search(r"\.setARGB\((0x[0-9a-fA-F]+)\)", b)
        argb = int(col.group(1), 16) if col else 0x00FFFFFF
        dye = re.search(r"\.setColor\(Dyes\.(\w+)\)", b)
        ts = re.search(r"\.setIconSet\(\s*TextureSet\.(\w+)", b)
        flags = [
            k for k in (
                "addDustItems", "addMetalItems", "addPlasma", "addCell", "addGemItems",
                "addOreItems", "addToolHeadItems", "addGearItems", "addGas", "addFluid",
            )
            if re.search(r"\." + k + r"\(", b)
        ]
        out[sym] = {
            "material": mat,
            "method": meth,
            "argb": "0x%08x" % argb,
            "color_hex": "#%06x" % (argb & 0xFFFFFF),
            "dye": dye.group(1) if dye else None,
            "icon_set": ts.group(1) if ts else None,
            "flags": flags,
            "melting_point": (
                re.search(r"\.setMeltingPoint\(([\d_]+)\)", b).group(1).replace("_", "")
                if re.search(r"\.setMeltingPoint\(([\d_]+)\)", b) else None
            ),
        }
    return out


def gt5_form_entries(rec):
    gas_cell = {"H", "He", "N", "O", "F", "Cl", "Ar", "Rn"}
    sym = rec["symbol"]
    forms = []
    if "addMetalItems" in rec["flags"]:
        forms.append({"key": "ingot", "label_zh": FORM_ZH["ingot"], "icon": "ingot", "item": f"{rec['material']} Ingot"})
    if "addDustItems" in rec["flags"]:
        forms.append({"key": "dust", "label_zh": FORM_ZH["dust"], "icon": "dust", "item": f"{rec['material']} Dust"})
    if "addCell" in rec["flags"]:
        state = "gas" if sym in gas_cell else ("liquid" if sym == "Hg" else "unspecified")
        forms.append({
            "key": "cell",
            "label_zh": FORM_ZH["cell"],
            "icon": "cell",
            "alt_icons": ["droplet"],
            "fluid_state": state,
            "item": f"{rec['material']} Cell",
        })
    if "addPlasma" in rec["flags"]:
        forms.append({
            "key": "plasma",
            "label_zh": FORM_ZH["plasma"],
            "icon": "plasma_cell",
            "alt_icons": ["plasma_droplet"],
            "item": f"{rec['material']} Plasma Cell",
        })
    if "addGemItems" in rec["flags"]:
        forms.append({"key": "gem", "label_zh": FORM_ZH["gem"], "icon": "gem", "item": f"{rec['material']} Gem"})
    return forms


def scan_top_level_calls(block: str):
    """扫描链式调用里 depth==0 的顶层方法，返回 [(method, arg_text)]。
    用于跳过 .liquid(new FluidBuilder().color(...)) 里嵌套的 .color。"""
    calls = []
    depth = 0
    i = 0
    n = len(block)
    while i < n:
        c = block[i]
        if c == '"':
            j = i + 1
            while j < n and block[j] != '"':
                j += 2 if block[j] == "\\" else 1
            i = j + 1
            continue
        if c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
        elif c == "." and depth == 0:
            m = re.match(r"\.(\w+)", block[i:])
            if m:
                name = m.group(1)
                j = i + len(m.group(0))
                if j < n and block[j] == "(":
                    d = 1
                    k = j + 1
                    in_str = False
                    while k < n and d:
                        ch = block[k]
                        if in_str:
                            if ch == "\\":
                                k += 1
                            elif ch == '"':
                                in_str = False
                        elif ch == '"':
                            in_str = True
                        elif ch == "(":
                            d += 1
                        elif ch == ")":
                            d -= 1
                        k += 1
                    calls.append((name, block[j + 1:k - 1]))
                    i = k
                    continue
        i += 1
    return calls


def parse_gtm(text: str):
    """返回 {symbol: record}；矿岩/同位素块跳过，只保留 118 种元素基础材料。"""
    starts = list(re.finditer(r"^        (\w+) = new Material\.Builder", text, re.M))
    special = {"U": "U238", "Pu": "Pu239"}  # 这两个元素在 GTM 里以同位素名注册为主材料
    blocks = {}
    for m in starts:
        end = text.find(".buildAndRegister();", m.start())
        block = text[m.start():end + len(".buildAndRegister();")]
        calls = scan_top_level_calls(block)
        el = None
        for name, arg in calls:
            if name == "element":
                mm = re.search(r"GTElements\.(\w+)", arg)
                if mm:
                    el = mm.group(1)
        if not el:
            continue
        sym = el if el in Z_OF else None
        if sym is None:
            for s, iso in special.items():
                if el == iso:
                    sym = s
        if sym is None or sym in blocks:
            continue
        color = sec = icon = None
        forms = []
        for name, arg in calls:
            if name == "color":
                mm = re.search(r"(0x[0-9a-fA-F]+|\d+)", arg)
                if mm:
                    color = "#%06x" % (int(mm.group(1), 0) & 0xFFFFFF)
            elif name == "secondaryColor":
                mm = re.search(r"(0x[0-9a-fA-F]+|\d+)", arg)
                if mm:
                    sec = "#%06x" % (int(mm.group(1), 0) & 0xFFFFFF)
            elif name == "iconSet":
                icon = arg.strip()
            elif name in ("ingot", "dust", "gas", "liquid", "plasma", "fluid", "ore"):
                forms.append(name)
        blocks[sym] = {
            "material": m.group(1),
            "color_hex": color,
            "secondary_color_hex": sec,
            "icon_set": icon,
            "forms": forms,
        }
    return blocks


def gtm_icon(form: str) -> str:
    return {
        "ingot": "ingot",
        "dust": "dust",
        "gas": "droplet",
        "liquid": "droplet",
        "fluid": "droplet",
        "plasma": "plasma_droplet",
        "none": "swatch",
        "swatch": "swatch",
    }.get(form, "swatch")


def main():
    names = {e["symbol"]: e for e in json.load(open(BASE / "gt_element_colors.json", encoding="utf-8"))["elements"]}
    gt5_text = Path("/tmp/mi265").read_text(encoding="utf-8")
    gtm_text = Path("/tmp/ElementMaterials.java").read_text(encoding="utf-8")
    gt5_raw = parse_gt5(gt5_text)
    gtm_raw = parse_gtm(gtm_text)

    gt5_elems = []
    for i, sym in enumerate(SYMBOLS, 1):
        meta = names[sym]
        raw = gt5_raw.get(sym)
        if raw:
            g5 = {
                "Z": i, "symbol": sym, "name_cn": meta["name_cn"], "name_en": meta["name_en"],
                "present": True,
                "material": raw["material"],
                "color_hex": raw["color_hex"],
                "argb": raw["argb"],
                "ui_color_hex": lift_hex(raw["color_hex"]),
                "dye": raw["dye"],
                "icon_set": raw["icon_set"],
                "melting_point_k": int(raw["melting_point"]) if raw["melting_point"] else None,
                "forms": gt5_form_entries({**raw, "symbol": sym}),
                "extra_prefixes": [x for x in ("ore", "toolHead", "gear") if "add" + x[0].upper() + x[1:] + "Items" in raw["flags"]],
                "notes": "Cl 未显式 setARGB，按 GT5U 默认 0xffffff" if sym == "Cl" else "",
            }
        else:
            g5 = {
                "Z": i, "symbol": sym, "name_cn": meta["name_cn"], "name_en": meta["name_en"],
                "present": False,
                "material": None,
                "color_hex": None,
                "argb": None,
                "ui_color_hex": None,
                "dye": None,
                "icon_set": None,
                "melting_point_k": None,
                "forms": [],
                "extra_prefixes": [],
                "notes": "GTNH 2.9.0 (GT5U 5.09.54.265) 未注册该元素材料；GT 合并模式由 GTM 补齐",
            }
        gt5_elems.append(g5)

    gtm_elems = []
    for i, sym in enumerate(SYMBOLS, 1):
        meta = names[sym]
        raw = gtm_raw.get(sym, {})
        forms = raw.get("forms", [])
        color = meta["gt_color_hex"]
        primary = meta["gt_form"]
        form_objs = [
            {"key": f, "label_zh": FORM_ZH.get(f, f), "icon": gtm_icon(f)}
            for f in forms if f != "ore"
        ]
        if not form_objs:
            form_objs = [{"key": "none", "label_zh": "无形态", "icon": "swatch"}]
        gtm_elems.append({
            "Z": i, "symbol": sym, "name_cn": meta["name_cn"], "name_en": meta["name_en"],
            "present": True,
            "material": raw.get("material", meta["name_en"]),
            "color_hex": color,
            "ui_color_hex": lift_hex(color),
            "secondary_color_hex": raw.get("secondary_color_hex"),
            "icon_set": raw.get("icon_set") or meta.get("gt_iconSet"),
            "primary_form": primary,
            "forms": form_objs,
            "raw_forms": forms,
            "notes": meta.get("notes", ""),
        })

    # 合并：GT5 存在则用 GT5，否则用 GTM
    merged = []
    for g5, gtm in zip(gt5_elems, gtm_elems):
        use5 = g5["present"]
        merged.append({
            "Z": g5["Z"], "symbol": g5["symbol"], "name_cn": g5["name_cn"], "name_en": g5["name_en"],
            "color_hex": g5["color_hex"] if use5 else gtm["color_hex"],
            "ui_color_hex": g5["ui_color_hex"] if use5 else gtm["ui_color_hex"],
            "color_source": "gt5" if use5 else "gtm",
            "forms": g5["forms"] if use5 else gtm["forms"],
            "forms_source": "gt5" if use5 else "gtm",
            "gt5": {
                "present": g5["present"],
                "color_hex": g5["color_hex"],
                "icon_set": g5["icon_set"],
                "forms": [f["key"] for f in g5["forms"]],
            },
            "gtm": {
                "color_hex": gtm["color_hex"],
                "secondary_color_hex": gtm["secondary_color_hex"],
                "primary_form": gtm["primary_form"],
                "forms": [f["key"] for f in gtm["forms"]],
                "icon_set": gtm["icon_set"],
            },
        })

    # 统计
    form_counter = Counter(f["key"] for e in gt5_elems for f in e["forms"])
    combo_counter = Counter(tuple(f["key"] for f in e["forms"]) for e in gt5_elems if e["present"])
    gtm_form_counter = Counter(f["key"] for e in gtm_elems for f in e["forms"])
    missing = [f"{e['Z']} {e['symbol']} ({e['name_cn']})" for e in gt5_elems if not e["present"]]
    fallback_forms = Counter(
        e["gtm"]["primary_form"] for e in merged if e["color_source"] == "gtm"
    )
    gt5_stats = {
        "present": sum(e["present"] for e in gt5_elems),
        "missing": sum(not e["present"] for e in gt5_elems),
        "form_counts": dict(form_counter),
        "form_combinations": {"+".join(k): v for k, v in combo_counter.items()},
        "missing_symbols": [e["symbol"] for e in gt5_elems if not e["present"]],
    }
    gtm_stats = {
        "present": len(gtm_elems),
        "form_counts": dict(gtm_form_counter),
        "no_form_elements": [e["symbol"] for e in gtm_elems if e["primary_form"] == "none"],
    }
    merged_stats = {
        "color_from_gt5": sum(1 for e in merged if e["color_source"] == "gt5"),
        "color_from_gtm": sum(1 for e in merged if e["color_source"] == "gtm"),
        "fallback_primary_form": dict(fallback_forms),
    }

    schema = "atomotheca.element-series.v1"
    gt5_doc = {
        "schema": schema, "series": "gt5", "pack": "GTNH 2.9.0", "source": GT5_SOURCE,
        "rules": {
            "color": "GT5U MaterialsInit.setARGB 低 24 位；未设置时用默认 0xffffff",
            "ui_color": "暗色 UI 建议色：保持 HSL 色相/饱和度，仅把 L 抬到 >= 0.42",
            "forms": "只取 MaterialBuilder 显式调用 addDustItems/addMetalItems/addCell/addPlasma/addGemItems；ore/toolHead/gear 放 extra_prefixes",
            "fluid_cell": "cell 形态默认画流体单元（cell），可切换为 AE2 风格液滴（droplet）",
            "plasma": "plasma 是 Plasma Cell，默认等离子单元，可切换为发光液滴",
        },
        "stats": gt5_stats,
        "elements": gt5_elems,
    }
    gtm_doc = {
        "schema": schema, "series": "gtm", "pack": "GTM / GTCEu Modern 1.20.1", "source": GTM_SOURCE,
        "rules": {
            "color": "沿用已提取的 118 元素主色；secondaryColor 为图标暗部辅助色",
            "ui_color": "同 GT5：HSL L 抬到 >= 0.42",
            "forms": "取顶层 ingot/dust/gas/liquid/plasma/fluid；ore 不入展示；无形态记 swatch",
            "gas_liquid_fluid": "统一映射为液滴 droplet（气体/液体/流体），plasma 映射为发光液滴",
        },
        "stats": gtm_stats,
        "elements": gtm_elems,
    }
    merged_doc = {
        "schema": schema, "series": "gt-merged", "pack": "GTNH 2.9.0 GT5 + GTM fallback",
        "sources": {"gt5": GT5_SOURCE, "gtm": GTM_SOURCE},
        "rules": {
            "priority": "GT5 (GTNH 2.9.0) 优先；GT5 没有的 42 个元素用 GTM 颜色与形态补齐",
            "forms_note": "GT5 的流体形态是 cell（单元，可切换液滴）；GTM 的 gas/liquid/fluid 直接画液滴",
        },
        "stats": merged_stats,
        "elements": merged,
    }

    for fn, doc in (
        ("gtnh-2.9.0-gt5-elements.json", gt5_doc),
        ("gtm-elements.json", gtm_doc),
        ("gt-merged-elements.json", merged_doc),
    ):
        (HERE / fn).write_text(json.dumps(doc, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    print("GT5 stats", json.dumps(gt5_stats, ensure_ascii=False))
    print("GTM stats", json.dumps(gtm_stats, ensure_ascii=False))
    print("merged stats", json.dumps(merged_stats, ensure_ascii=False))
    print("missing", missing)
    for s in ("H", "C", "Si", "O", "Fe", "Au", "Hg", "Ne", "Ge", "Br"):
        e = next(x for x in merged if x["symbol"] == s)
        print(s, e["color_hex"], e["color_source"], [f["key"] for f in e["forms"]], "| gtm", e["gtm"]["forms"], e["gtm"]["color_hex"])


if __name__ == "__main__":
    main()
