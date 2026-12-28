#!/usr/bin/env python3
"""TG CHROMA's own registry (docs/design/tg-chroma/TG_CHROMA_v1.3.html) -> Source/ui/PolarRoles.inc: every role (key, name, group, POLAR's colour), and which
role each shade of the approved design belongs to. Run it again if the tool's registry ever changes; the app reads nothing from the HTML itself."""
import json, os, re
here = os.path.dirname(os.path.abspath(__file__)); root = os.path.join(here, "..", "..")
line = next(l for l in open(os.path.join(root, "docs/design/tg-chroma/TG_CHROMA_v1.3.html"), encoding="utf-8") if l.startswith("const META="))
meta, _ = json.JSONDecoder().raw_decode(line[len("const META="):])
roles = [(k, label, g, d.lower()) for g, rs in meta["groups"] for k, label, d in rs]
assert [r[0] for r in roles] == list(meta["defaults"]) and all(meta["defaults"][k].lower() == d for k, _, _, d in roles)
index = {r[0]: i for i, r in enumerate(roles)}
identity = re.compile(r"^(source|track|section)\d+$|^send[AB]$|^master$")   # asked for by number, never by shade
# where the tool lists one shade under several roles, or the app uses a shade the tool's preview doesn't have: what the app draws with it
own = {"button": "34434e 27333e 202832 2a3541 185267", "panel": "202630 1b222c 222932 222933 1a2029", "toolbar": "1b2029 232934 222833 161a22 0b0e13", "field": "121922 141b24 0f141a 10151c", "focus": "31d3f7", "accent": "39c5f0 39c8f4 2fc8ff 52d8ff",
       "text": "ffffff e6eef5", "muted": "b8c6d4", "meterhigh": "ffc45c f2c14e f3c06b e9bd58 e0a020 e0a030 ffbf4a ffd58d f0a060", "meterclip": "ff5a5f e03a3a e03535", "record": "ff5971 ff5c7a f28b82",
       "activity": "74dba6 35b04a 9ff0c8 8ff0bf 5fc98f", "gridline": "263442", "graphbg": "101721", "modaccent": "b08dff b291f5 8d7fb4"}
shade = {}
for _, (role, colour) in meta["lookup"].items(): shade.setdefault(colour[1:7].lower(), role)
for k, _, _, d in roles:
    if not identity.match(k): shade[d[1:]] = k if shade.get(d[1:]) is None or meta["defaults"][shade[d[1:]]].lower() != d else shade[d[1:]]
for role, cs in own.items():
    for c in cs.split(): shade[c] = role
out = ["// Made by tools/scheme/make_roles.py from TG CHROMA v1.3's own registry (docs/design/tg-chroma). Don't edit by hand", "static constexpr RoleInfo kRoles[] = {"]
out += ['    { "%s", "%s", "%s", 0xff%s },' % (k, l, g, d[1:]) for k, l, g, d in roles]
out += ["};", "static constexpr Shade kShades[] = {"]
items = ["{ 0x%s, %d }" % (c, index[r]) for c, r in sorted(shade.items())]
out += ["    " + ", ".join(items[i:i + 10]) + "," for i in range(0, len(items), 10)] + ["};", ""]
open(os.path.join(root, "Source/ui/PolarRoles.inc"), "w", encoding="utf-8").write("\n".join(out)); print(len(roles), "roles,", len(shade), "shades")
