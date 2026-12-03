#!/usr/bin/env python3
"""lessons2xml: turn the Markdown + YAML lessons into one XML file the app can read.

Inkscape has no YAML or JSON parser, but it has a full XML reader. So the
lessons stay as Markdown + YAML (easy to write, checked by lessonlint.py) and
this script converts them to share/tutorial-mode/lessons.xml.

It also fills in the machine templates ({{cut.stroke}} etc.), turns the
Markdown emphasis into Pango markup, and copies the lesson media files.

Usage: python lessons2xml.py [lessons_dir] [out_dir]
Defaults: tutorial/lessons and share/tutorial-mode next to this script.
Needs PyYAML. Re-run it after editing a lesson, then rebuild/install.
"""
import html
import re
import shutil
import sys
from pathlib import Path
from xml.sax.saxutils import quoteattr

import yaml

HERE = Path(__file__).resolve().parent
TEMPLATE = re.compile(r"\{\{\s*([^}]+?)\s*\}\}")


def lookup(expr, cfg):
    m = re.fullmatch(r"([\w.]+)(?:\[(\d+)\])?", expr)
    if not m:
        raise KeyError(expr)
    cur = cfg
    for part in m.group(1).split("."):
        cur = cur[part]
    if m.group(2) is not None:
        cur = cur[int(m.group(2))]
    return cur


def fill(text, cfg):
    def rep(m):
        expr, _, flt = m.group(1).partition("|")
        try:
            v = lookup(expr.strip(), cfg)
            if flt.strip() == "rgba":  # "#0000ff" -> "0000ffff" for Inkscape's RGBA box
                return str(v).lstrip("#").lower() + "ff"
        except (KeyError, IndexError, TypeError):
            sys.exit(f"template {{{{{m.group(1)}}}}} not found in machine config")
        return fmt(v)
    return TEMPLATE.sub(rep, text)


def fmt(v):
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, float) and v.is_integer():
        return str(int(v))
    return str(v)


def markup(text, keep_lines=False):
    """Markdown-ish text -> Pango markup (bold, italic, paragraphs).
    keep_lines: keep every line break (step instructions: outcome line, then numbered how-to)."""
    out = html.escape(text.strip(), quote=False)
    out = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", out)
    out = re.sub(r"\*(.+?)\*", r"<i>\1</i>", out)
    out = re.sub(r"`(.+?)`", r"<tt>\1</tt>", out)
    if keep_lines:
        return re.sub(r"\n\s*\n", "\n", out)
    # Single newlines inside a paragraph become spaces; blank lines stay.
    paras = [" ".join(p.split("\n")) for p in re.split(r"\n\s*\n", out)]
    return "\n\n".join(paras)


def el(tag, text=None, **attrs):
    a = "".join(f" {k}={quoteattr(fmt(v))}" for k, v in attrs.items() if v is not None)
    if text is None:
        return f"<{tag}{a}/>"
    return f"<{tag}{a}>{html.escape(text, quote=False)}</{tag}>"


def check_xml(node, cfg, indent):
    """A check mapping -> <check name=...> with <arg> children."""
    pad = " " * indent
    lines = []
    if isinstance(node, list):  # list under all/any
        for sub in node:
            lines += check_xml(sub, cfg, indent)
        return lines
    for name, val in node.items():
        if name is False:
            name = "no"
        name = str(name)
        if name in ("all", "any"):
            lines.append(f"{pad}<check name={quoteattr(name)}>")
            lines += check_xml(val, cfg, indent + 2)
            lines.append(f"{pad}</check>")
        elif name in ("not",):
            lines.append(f"{pad}<check name='not'>")
            lines += check_xml(val, cfg, indent + 2)
            lines.append(f"{pad}</check>")
        elif isinstance(val, dict):
            lines.append(f"{pad}<check name={quoteattr(name)}>")
            for k, v in val.items():
                if isinstance(v, dict):
                    attrs = {kk: fill(fmt(vv), cfg) for kk, vv in v.items()}
                    lines.append(f"{pad}  " + el("arg", key=k, **attrs))
                elif isinstance(v, list):
                    joined = "|".join(fill(fmt(x), cfg) for x in v)
                    lines.append(f"{pad}  " + el("arg", key=k, value=joined, list="true"))
                else:
                    lines.append(f"{pad}  " + el("arg", key=k, value=fill(fmt(v), cfg)))
            lines.append(f"{pad}</check>")
        else:  # scalar, e.g. tool_active: node, dialog_open: x, auto: true
            lines.append(f"{pad}" + el("check", name=name, value=fill(fmt(val), cfg)))
    return lines


def parse_lesson(path):
    text = path.read_text(encoding="utf-8").replace("\r\n", "\n")
    m = re.match(r"---\n(.*?)\n---\n(.*)", text, re.S)
    if not m:
        sys.exit(f"{path.name}: missing front matter")
    meta = yaml.safe_load(m.group(1)) or {}
    body = m.group(2)
    parts = re.split(r"^## ", body, flags=re.M)
    intro, steps, recap = parts[0], [], ""
    for part in parts[1:]:
        title, _, rest = part.partition("\n")
        title = title.strip()
        if title.lower() == "recap":
            recap = rest
            continue
        sid = title.split(":", 1)[1].strip()
        cm = re.search(r"```check\n(.*?)\n```", rest, re.S)
        check = yaml.safe_load(cm.group(1)) if cm else {"auto": True}
        if cm:
            rest = rest.replace(cm.group(0), "")
        items = re.findall(r"^- (Hint|Demo|Solve): (.+)$", rest, re.M)
        say = "\n".join(l for l in rest.splitlines() if l.strip() and not l.startswith("- "))
        steps.append({"id": sid, "say": say, "items": items, "check": check})
    return meta, intro, steps, recap


def main(src, out):
    curriculum = yaml.safe_load((src / "curriculum.yaml").read_text(encoding="utf-8"))
    tools = yaml.safe_load((src / "registry" / "tools.yaml").read_text(encoding="utf-8"))
    out.mkdir(parents=True, exist_ok=True)
    lines = ['<?xml version="1.0" encoding="UTF-8"?>',
             "<!-- Generated by tutorial/lessons2xml.py. Do not edit; edit the .md lessons. -->",
             "<tutorial>"]
    always = tools.get("always_unlocked", [])
    for kind in ("tools", "commands"):
        for name, spec in (tools.get(kind) or {}).items():
            action = (spec or {}).get("action")
            target, tkind = None, "command"
            if action:
                mm = re.fullmatch(r"win\.(tool-switch|dialog-open)\('(.+)'\)", action)
                if mm:
                    tkind = "tool" if mm.group(1) == "tool-switch" else "dialog"
                    target = mm.group(2)
            lines.append("  " + el("tool", name=name, kind=tkind, target=target, action=action,
                                    always="true" if name in always else None))

    # Curriculum tree and pathways (Welcome screen and Curriculum map; read by src/tutorial/curriculum.cpp).
    lines.append("  " + el("curriculum", title=curriculum.get("title"))[:-2] + ">")
    for mid, m in (curriculum.get("modules") or {}).items():
        m = m or {}
        lines.append("    " + el("cmodule", id=mid, title=m.get("title"), track=m.get("track"),
                                  prereq=" ".join(m.get("prereq") or []) or None))
    for pid, p in (curriculum.get("pathways") or {}).items():
        p = p or {}
        mods = p.get("modules")
        everything = mods == "all"
        lines.append("    " + el("pathway", id=pid, title=p.get("title"), blurb=p.get("blurb"),
                                  note=p.get("note"), variant=p.get("variant"),
                                  modules=None if everything else " ".join(mods or []),
                                  all="true" if everything else None))
    lines.append("  </curriculum>")

    # Machines (Welcome machine picker and Laser pre-flight checks).
    for mf in sorted((src / "lasers").glob("*.yaml")):
        mc = yaml.safe_load(mf.read_text(encoding="utf-8")) or {}
        bed = mc.get("bed_mm") or [None, None]
        cut, score, engrave = mc.get("cut") or {}, mc.get("score") or {}, mc.get("engrave") or {}
        lines.append("  " + el("machine", id=mc.get("id", mf.stem), name=mc.get("name"), kind=mc.get("kind"),
                                bed_w_mm=bed[0], bed_h_mm=bed[1],
                                cut_stroke=cut.get("stroke"), cut_name=cut.get("stroke_name"),
                                cut_max_mm=cut.get("max_width_mm"),
                                score_stroke=score.get("stroke"), score_name=score.get("stroke_name"),
                                score_max_mm=score.get("max_width_mm"),
                                engrave_fill=engrave.get("fill"), kerf_mm=mc.get("kerf_mm"),
                                min_feature_mm=mc.get("min_feature_mm"),
                                export=(mc.get("export") or {}).get("format")))

    for mod_file in sorted(src.glob("*/*/module.yaml")):
        mod = yaml.safe_load(mod_file.read_text(encoding="utf-8"))
        cfg = {}
        if mod.get("machine"):
            cfg = yaml.safe_load((src / "lasers" / f"{mod['machine']}.yaml").read_text(encoding="utf-8"))
        mid = mod["id"]
        ctitle = curriculum["modules"].get(mid, {}).get("title", mod.get("title"))
        lines.append("  " + el("module", id=mid, title=ctitle, machine=cfg.get("name"))[:-2] + ">")
        media_out = out / "media" / mid
        for lid in mod.get("lessons", []):
            lp = mod_file.parent / f"{lid}.md"
            if not lp.exists():
                continue
            meta, intro, steps, recap = parse_lesson(lp)
            setup = (meta.get("setup") or {}).get("open")
            if setup:
                media_out.mkdir(parents=True, exist_ok=True)
                shutil.copy2(mod_file.parent / setup, media_out / Path(setup).name)
                setup = f"media/{mid}/{Path(setup).name}"
            requires = " ".join(meta.get("requires") or [])
            lines.append("    " + el("lesson", id=lid, title=fill(meta["title"], cfg),
                                      minutes=meta.get("minutes"), requires=requires or None,
                                      setup=setup)[:-2] + ">")
            for kind in ("tools", "commands"):
                for t in (meta.get("unlocks") or {}).get(kind) or []:
                    lines.append("      " + el("unlock", name=t))
            lines.append("      " + el("intro", markup(fill(intro, cfg))))
            for s in steps:
                lines.append("      " + el("step", id=s["id"])[:-2] + ">")
                lines.append("        " + el("say", markup(fill(s["say"], cfg), keep_lines=True)))
                for kind, txt in s["items"]:
                    lines.append("        " + el(kind.lower(), fill(txt, cfg)))
                lines += check_xml(s["check"], cfg, 8)
                lines.append("      </step>")
            lines.append("      " + el("recap", markup(fill(recap, cfg))))
            lines.append("    </lesson>")
        lines.append("  </module>")
    lines.append("</tutorial>")
    (out / "lessons.xml").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {out / 'lessons.xml'}")


if __name__ == "__main__":
    src = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE / "lessons"
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else HERE.parent / "share" / "tutorial-mode"
    main(src, out)
