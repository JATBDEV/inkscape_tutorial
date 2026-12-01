#!/usr/bin/env python3
"""lessonlint: validate Inkscape tutorial lessons.

Usage: python3 lessonlint.py [root]    (default: the folder this file is in)
Needs PyYAML. Exit code 1 if any ERROR is found; warnings do not fail.
"""
import re
import sys
from pathlib import Path

import yaml

TEMPLATE = re.compile(r"\{\{\s*([^}]+?)\s*\}\}")
errors, warnings = [], []


def err(where, msg):
    errors.append(f"ERROR   {where}: {msg}")


def warn(where, msg):
    warnings.append(f"warning {where}: {msg}")


def load_yaml(path):
    try:
        return yaml.safe_load(path.read_text(encoding="utf-8")) or {}
    except yaml.YAMLError as e:
        err(path.name, f"invalid YAML: {e}")
        return {}


def resolve(expr, cfg):
    """Look up 'cut.stroke' or 'bed_mm[0]' in the machine config."""
    m = re.fullmatch(r"([\w.]+)(?:\[(\d+)\])?", expr)
    if not m:
        return False
    cur = cfg
    for part in m.group(1).split("."):
        if not isinstance(cur, dict) or part not in cur:
            return False
        cur = cur[part]
    if m.group(2) is not None:
        return isinstance(cur, list) and int(m.group(2)) < len(cur)
    return True


def check_templates(where, text, cfg):
    for expr in TEMPLATE.findall(text):
        if not resolve(expr, cfg):
            err(where, f"template {{{{{expr}}}}} not found in machine config")


def walk_check(where, node, allowed):
    """Every key that names a check must be in the registry."""
    if isinstance(node, dict):
        for k, v in node.items():
            if k is False:
                err(where, "unknown check 'False': YAML turned an unquoted no: into false; write \"no\": with quotes")
            elif k not in allowed:
                err(where, f"unknown check '{k}'")
            if k in ("all", "any"):
                for sub in v or []:
                    walk_check(where, sub, allowed)
            elif k == "not":
                walk_check(where, v, allowed)
    else:
        err(where, "a check must be a mapping like 'object: {...}'")


def parse_lesson(path):
    text = path.read_text(encoding="utf-8")
    m = re.match(r"---\n(.*?)\n---\n(.*)", text, re.S)
    if not m:
        err(path.name, "missing front matter (--- block at top)")
        return None
    try:
        meta = yaml.safe_load(m.group(1)) or {}
    except yaml.YAMLError as e:
        err(path.name, f"front matter is not valid YAML: {e}")
        return None
    body = m.group(2)
    steps, recap = [], False
    parts = re.split(r"^## ", body, flags=re.M)
    for part in parts[1:]:
        title, _, rest = part.partition("\n")
        title = title.strip()
        if title.lower() == "recap":
            recap = rest
            continue
        if not title.lower().startswith("step:"):
            warn(path.name, f"heading '## {title}' is not 'Step: id' or 'Recap'")
            continue
        sid = title.split(":", 1)[1].strip()
        check_m = re.search(r"```check\n(.*?)\n```", rest, re.S)
        check = None
        if check_m:
            try:
                check = yaml.safe_load(check_m.group(1))
            except yaml.YAMLError as e:
                err(path.name, f"step '{sid}': check is not valid YAML: {e}")
            rest_text = rest.replace(check_m.group(0), "")
        else:
            rest_text = rest
        hints = re.findall(r"^- (Hint|Demo): (.+)$", rest_text, re.M)
        say = "\n".join(
            l for l in rest_text.splitlines() if l.strip() and not l.startswith("- ")
        )
        steps.append({"id": sid, "say": say.strip(), "hints": hints,
                      "check": check, "has_check": bool(check_m)})
    return {"meta": meta, "steps": steps, "recap": recap, "intro": body.split("## ")[0]}


def main(root):
    cur_path = root / "curriculum.yaml"
    if not cur_path.exists():
        err("curriculum.yaml", "not found")
        return
    cur = load_yaml(cur_path)
    modules = cur.get("modules", {})
    tools_reg = load_yaml(root / "registry" / "tools.yaml")
    known_tools = set(tools_reg.get("tools", {})) | set(tools_reg.get("commands", {}))
    allowed = set(load_yaml(root / "registry" / "checks.yaml").get("checks", []))

    # curriculum graph
    for mid, m in modules.items():
        for p in m.get("prereq", []):
            if p not in modules:
                err("curriculum.yaml", f"module {mid} requires unknown module {p}")
    state = {}

    def visit(n, trail):
        if state.get(n) == 2:
            return
        if state.get(n) == 1:
            err("curriculum.yaml", "prerequisite cycle: " + " -> ".join(trail + [n]))
            return
        state[n] = 1
        for p in modules.get(n, {}).get("prereq", []):
            if p in modules:
                visit(p, trail + [n])
        state[n] = 2

    for mid in modules:
        visit(mid, [])

    # modules with folders
    all_lesson_ids = set()
    for mod_file in root.glob("*/*/module.yaml"):
        mod = load_yaml(mod_file)
        where = f"{mod_file.parent.name}/module.yaml"
        if mod.get("id") not in modules:
            err(where, f"module id '{mod.get('id')}' not in curriculum.yaml")
        cfg = {}
        mc = mod.get("machine")
        if mc:
            mp = root / "lasers" / f"{mc}.yaml"
            if mp.exists():
                cfg = load_yaml(mp)
            else:
                err(where, f"machine file lasers/{mc}.yaml not found")
        lessons = mod.get("lessons", [])
        if len(set(lessons)) != len(lessons):
            err(where, "duplicate lesson ids")
        if mod.get("final_challenge") not in lessons:
            err(where, "final_challenge is not in lessons")
        all_lesson_ids.update(lessons)
        for lid in lessons:
            lp = mod_file.parent / f"{lid}.md"
            if not lp.exists():
                warn(where, f"lesson {lid} is planned but has no file yet")
                continue
            lint_lesson(lp, lid, mod, lessons, cfg, known_tools, allowed)


def lint_lesson(path, lid, mod, lessons, cfg, known_tools, allowed):
    name = path.name
    res = parse_lesson(path)
    if not res:
        return
    meta = res["meta"]
    for f in ("id", "title", "module", "minutes"):
        if f not in meta:
            err(name, f"front matter missing '{f}'")
    if meta.get("id") != lid:
        err(name, f"id '{meta.get('id')}' does not match file/module entry '{lid}'")
    if meta.get("module") != mod.get("id"):
        err(name, f"module '{meta.get('module')}' does not match folder module")
    for r in meta.get("requires", []) or []:
        if r not in lessons:
            err(name, f"requires unknown lesson '{r}'")
    unl = meta.get("unlocks", {}) or {}
    for kind in ("tools", "commands"):
        for t in unl.get(kind, []) or []:
            if t not in known_tools:
                err(name, f"unlocks unknown {kind[:-1]} '{t}' (add it to registry/tools.yaml)")
    if not res["steps"]:
        err(name, "no steps")
    if not res["recap"]:
        warn(name, "no '## Recap' section")
    mins = meta.get("minutes")
    if isinstance(mins, int) and mins > 15:
        warn(name, f"{mins} minutes is long; consider splitting")
    if len(res["steps"]) > 10:
        warn(name, f"{len(res['steps'])} steps is long; consider splitting")
    seen = set()
    setup_open = (meta.get("setup") or {}).get("open")
    if setup_open and not (path.parent / setup_open).exists():
        err(name, f"setup file {setup_open} not found")
    check_templates(name, res["intro"], cfg)
    if res["recap"]:
        check_templates(name, res["recap"], cfg)
    for s in res["steps"]:
        w = f"{name} step '{s['id']}'"
        if s["id"] in seen:
            err(w, "duplicate step id")
        seen.add(s["id"])
        if not s["say"]:
            err(w, "step has no instruction text")
        if not s["has_check"] and "auto" not in str(s):
            err(w, "step has no ```check block (use 'auto: true' for read-only steps)")
        if len([h for h in s["hints"] if h[0] == "Hint"]) < 2 and not any(
            h[0] == "Demo" for h in s["hints"]
        ):
            err(w, "needs at least two hints (or one Hint plus a Demo)")
        if s["check"] is not None:
            walk_check(w, s["check"], allowed)
        check_templates(w, s["say"] + "\n".join(h[1] for h in s["hints"]), cfg)
        if s["check"] is not None:
            check_templates(w, yaml.safe_dump(s["check"]), cfg)


if __name__ == "__main__":
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent
    main(root)
    for line in warnings + errors:
        print(line)
    print(f"\n{len(errors)} error(s), {len(warnings)} warning(s)")
    sys.exit(1 if errors else 0)
