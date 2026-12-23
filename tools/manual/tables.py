"""Reads the plugin's own tables out of its source, so the manual and the web page can never disagree with it."""
import ast, json, re
from pathlib import Path
root = Path(__file__).resolve().parents[2]

def table(text, name):
    body = text[text.index(f"{name}()\n"):]; body = body[body.index("static const std::vector"):]; body = body[body.index("{"):body.index("};\n")] + "}"
    body = re.sub(r"//[^\n]*", "", body); body = re.sub(r"(\d+\.?\d*)f\b", r"\1", body)
    return ast.literal_eval(body.replace("{", "[").replace("}", "]"))

rooms = (root / "Source/Rooms.h").read_text()
gear = lambda rows: [dict(name=n, blurb=b, tone=t[0]) for n, b, t in rows]
places = [dict(name=n, blurb=b, w=w, d=d, h=h, ring=r) for n, b, w, d, h, r in table(rooms, "places")]
speakers, microphones = gear(table(rooms, "speakers")), gear(table(rooms, "microphones"))
machines = [dict(name=r[0], blurb=r[1], tone=r[2][0], drive=r[3], hissDb=r[4], wowMs=r[5], flutterMs=r[6], bits=r[7]) for r in table(rooms, "machines")]
chords = [dict(name=n, steps=s) for n, s in table(rooms, "chords")]
presets = [dict(name=n, values=dict(v)) for n, v in table((root / "Source/Presets.h").read_text(), "factoryPresets")]
version = re.search(r"project\(AgainAndAgain VERSION ([\d.]+)", (root / "CMakeLists.txt").read_text())[1]
assert (len(places), len(speakers), len(microphones), len(machines), len(chords), len(presets)) == (10, 8, 7, 8, 10, 22)

def write_js():
    rows = lambda name, v: f"export const {name} = [\n" + ",\n".join("  " + json.dumps(x) for x in v) + "\n];\n"
    (root / "site/data.js").write_text("// Made by tools/manual/build.py from Source/Rooms.h and Source/Presets.h. Do not edit.\n" + f'export const version = "{version}";\n'
        + "".join(rows(n, v) for n, v in [("places", places), ("speakers", speakers), ("microphones", microphones), ("machines", machines), ("chords", chords), ("presets", presets)]))
if __name__ == "__main__": write_js()
