#!/usr/bin/env python3
"""Makes docs/Again-and-Again-Manual.pdf and the web page in site/, drawing the pictures with the plugin's own code.

    cmake --build build --target Art
    python3 tools/manual/build.py [work folder]        everything
    python3 tools/manual/build.py --web                only the web page, which needs no pictures

Needs Google Chrome for the PDF. Set CHROME if it lives somewhere else.
"""
import math, os, shutil, subprocess, sys, tempfile
from pathlib import Path
import tables, words as W, web
from tables import *

args = [a for a in sys.argv[1:] if not a.startswith("--")]
work = Path(args[0] if args else tempfile.mkdtemp(prefix="again-manual-")).resolve(); art = work / "art"
INK, CREAM, TOM, MUST, TEAL, NIGHT = "#24172b", "#f8ebce", "#e0503a", "#f0b53c", "#2f9490", "#3b2350"

# ---------------------------------------------------------------- pictures
shots = []
def near(w): return f"{260 - w // 2},92,{w + 16},286"   # a room w wide, without the words beside it
def shot(name, scale, area, settings=""): shots.append(f"{name} {scale} {area} {settings}")
room, fullw = "8,92,512,286", "0,0,1120,826"
shot("logo", 6, "logo"); shot("long", 0, "outline", "This is a room. I will say this once, and then the room will say it for me."); shot("short", 0, "outline", "I will only say this once.")
shot("window", 2, fullw, "preset=0 take=5")
shot("window-tank", 2, fullw, "preset=5 take=16")
shot("cover", 2.6, "0,92,1120,286", "preset=8 place1=0 place2=6 take=5")
for i in range(10): shot(f"icon{i}", 6, f"icon={i}"); shot(f"place{i}", 2.4, room, f"place1={i} room=2 sofas1={30 if i in (0, 1, 5, 6) else 0}")
for i in range(8): shot(f"speaker{i}", 5, f"speaker={i}")
for i in range(7): shot(f"mic{i}", 5, f"mic={i}")
for n, _ in W.tapes: shot(f"tape{n}", 2.2, "20,376,1080,76", f"only=tape preset=0 takes=32 take={n}")
shot("peek", 2, "0,0,1120,452", "preset=8 take=6"); shot("shelf", 2.2, "0,442,1120,70", "only=shelf preset=0 take=5"); shot("shelf-big", 5, "270,442,260,70", "only=shelf preset=0 take=9")
shot("walls-a", 3, near(300), "place1=0 width1=2.2 height1=2.2"); shot("walls-b", 3, near(380), "place1=0 width1=9 height1=4")
shot("mic-a", 3, near(338), "place1=0 spkX1=30 spkY1=30 micX1=44 micY1=30 sofas1=0"); shot("mic-b", 3, near(338), "place1=0 spkX1=12 spkY1=20 micX1=72 micY1=80 sofas1=0")
shot("sofas-a", 3, near(319), "place1=8 sofas1=0"); shot("sofas-b", 3, near(319), "place1=8 sofas1=100")
shot("creep-a", 3, near(335), "place1=6"); shot("creep-b", 3, near(300), "place1=6 width1=2.2 height1=3 depth1=2.4")
shot("wander", 3, room, "place1=7 sofas1=0"); shot("clap", 3, room, "place1=1 clap=1")
shot("door", 2.4, "0,92,1120,286", "preset=8 take=7"); shot("tuned", 2.6, room, "place1=6 key=3 chord=4"); shot("untuned", 2.6, room, "place1=6")

def draw():
    tool = root / "build/Art"
    if not tool.exists(): sys.exit("build it first: cmake --build build --target Art")
    shutil.rmtree(art, ignore_errors=True); work.mkdir(parents=True, exist_ok=True); jobs = []
    heavy = [s for s in shots if "take=" in s] + [s for s in shots if "take=" not in s]
    for i in range(6):
        (work / f"list{i}").write_text("\n".join(heavy[i::6])); jobs.append(subprocess.Popen([str(tool), str(art), str(work / f"list{i}")], cwd="/"))
    if any([j.wait() for j in jobs]) or len(list(art.iterdir())) != len(shots): sys.exit("some pictures did not draw")

# ---------------------------------------------------------------- pages
total = 15; pages = []
def img(name, alt="", cls=""): return f'<img class="{cls}" src="art/{name}.png" alt="{alt}">'
def mix(a, b, t): a, b = [[int(c[i:i+2], 16) for i in (1, 3, 5)] for c in (a, b)]; return "#%02x%02x%02x" % tuple(round(x + (y - x) * t) for x, y in zip(a, b))
def box_colour(q): return CREAM if q == 0 else mix(TOM, MUST, q * 2) if q < .5 else mix(MUST, TEAL, q * 2 - 1)
def shelf(n):   # the page numbers are takes on a shelf
    return '<div class="shelf">' + "".join(f'<b class="{"now" if i == n else ""}" style="background:{box_colour(i / (total - 1))}"><i>{i}</i></b>' for i in range(total)) + "</div>"
stars = "".join(f'<i style="left:{(i * 197.3) % 1123:.0f}px;top:{8 + (i * 71.7) % 104:.0f}px;width:{2 + i % 3}px;opacity:{.25 + .12 * (i % 4)}"></i>' for i in range(46))
def page(title, sub, body, cls=""):
    n = len(pages); pages.append(f'<section class="page {cls}"><header>{stars}<h1>{title}</h1><p>{sub}</p><u class="moon"></u></header><main>{body}</main>{shelf(n)}</section>')
def card(pic, title, text, cls="", style=""): return f'<div class="card {cls}" style="{style}">{f"""<div class="pic">{pic}</div>""" if pic else ""}<div class="txt"><h3>{title}</h3><p>{text}</p></div></div>'
def dot(n, x=None, y=None): return f'<b class="dot"' + (f' style="left:{x:.2f}%;top:{y:.2f}%"' if x is not None else "") + f'>{n}</b>'
P = lambda ps, cls="": "".join(f'<p class="{cls}">{p}</p>' for p in ps)

pages.append(f'''<section class="page cover">{stars}{img("logo", "Again and Again", "logo")}<h2>The Owner&rsquo;s Manual</h2><p class="tag">Record it. Play it into a room. Record that.</p><p class="ver">For version {version}</p>
<div class="scene">{img("cover")}</div><div class="tapes">{"".join(img(f"tape{n}") for n in (0, 4, 8, 32))}</div></section>''')

page("This is a room", "What you have got, and how to start it", f'''<div class="two"><div><p class="lead">{W.lead}</p>{P(W.story)}</div>
<ol class="steps">{"".join(f"<li><b>{a}</b> {b}</li>" for a, b in W.steps)}</ol></div><div class="peek">{img("peek", "The Again and Again window")}</div>''')

page("What happens to a sentence", "The same tape, after more and more trips through the living room", '<div class="strips">' + "".join(f'<div><b>TAKE {n}</b>{img(f"tape{n}")}<span>{t}</span></div>' for n, t in W.tapes) + '''</div>
<div class="sum"><h2>The sum</h2><p>The room likes one note by <b>3 dB</b></p><i>&times;</i><p><b>10</b> takes</p><i>=</i><p><b>30 dB</b>, a thousand times the power</p></div><p class="foot">A room does not have to like a note very much. It only has to be asked often enough.</p>''')

spots = [(836, 8), (971, 50), (1062, 8), (806, 72), (97, 236), (192, 280), (244, 300), (414, 318), (320, 352), (560, 288), (1003, 236), (112, 404), (12, 480), (470, 452), (20, 520), (18, 566), (110, 650), (362, 650), (18, 706), (560, 520), (798, 520), (682, 571), (640, 626), (558, 706)]
legend = ["Presets", "Tape, or live", "Save your own", "What is going on, and what it is singing", "A wall. Drag it", "The speaker", "The microphone", "The person", "The cat", "The door", "Room 2", "The tape", "Takes, in boxes", "The last take. Drag it", "Which room you are setting", "Ten places", "Who uses which room", "Tune the walls", "This room", "Record", "Stop the tape, keep time, turn it over", "How it moves through the takes", "What it is played and recorded with", "Everything else"]
page("The whole house", "Everything in the picture can be clicked, dragged or startled", f'''<div class="map"><div class="shot">{img("window")}{"".join(dot(i + 1, x / 11.2, y / 8.26) for i, (x, y) in enumerate(spots))}</div>
<ul>{"".join(f"<li>{dot(i + 1)}<span>{t}</span></li>" for i, t in enumerate(legend))}</ul></div>''')

size = lambda p: " &times; ".join(f"{v:g}" for v in (p["w"], p["d"], p["h"])) + " m"
page("Ten places", "Click one to move in. Then move its walls, if it does not suit", '<div class="grid g5 places">' + "".join(card(img(f"place{i}"), p["name"], f'{p["blurb"]} {W.place_notes[i]}<span>{size(p)}<br>rings for {p["ring"][4]:g} s</span>') for i, p in enumerate(places)) + "</div>")

pics = dict(walls=img("walls-a") + img("walls-b"), mic=img("mic-a") + img("mic-b"), sofas=img("sofas-a") + img("sofas-b"), creep=img("creep-a") + img("creep-b"), wander=img("wander"), clap=img("clap"))
page("Moving things about", "Most of this happens in the picture, not on the knobs", '<div class="grid g3 moves">' + "".join(card(pics[k], a, b, "pair" if pics[k].count("<img") == 2 else "") for k, a, b in W.moves) + "</div>")

def road(k):
    out = ""
    for t in range(1, 13):
        share = [0, (t - 1) / 11, float(t > 6), float(t % 2 == 0), .5][k]; x = 16 + (t - 1) * 27
        out += f'<rect x="{x}" y="{6 + 40 * share:.1f}" width="22" height="26" rx="3" fill="{mix(MUST, "#83bdb7", share)}" stroke="{INK}" stroke-width="2.2"/><text x="{x + 11}" y="{23.5 + 40 * share:.1f}">{t}</text>'
    return f'<svg viewBox="0 0 346 78">{out}</svg>'
page("Two rooms and a door", "Click the door to choose who is recorded where", f'<div class="wide">{img("door")}</div><div class="routes">' + "".join(f'<div class="card route">{road(k)}<div class="txt"><h3>{a}</h3><p>{b}</p></div></div>' for k, (a, b) in enumerate(W.routes)) + '<div class="card note"><div class="txt"><h3>Moving in</h3><p>The <b>ROOM 1</b> and <b>ROOM 2</b> tabs choose which one you are furnishing. Both use the same speaker, microphone and tape machine. In the drawings, up is room 1 and down is room 2.</p></div></div></div>')

def keys(on):
    whites = [0, 2, 4, 5, 7, 9, 11]; out = ""
    for i in range(14): out += f'<rect x="{4 + i * 30}" y="4" width="30" height="96" rx="3" fill="{MUST if whites[i % 7] in on else CREAM}" stroke="{INK}" stroke-width="2.4"/>'
    for i in range(14):
        if i % 7 in (0, 1, 3, 4, 5): out += f'<rect x="{4 + i * 30 + 21}" y="4" width="18" height="58" rx="3" fill="{TOM if (whites[i % 7] + 1) in on else INK}" stroke="{INK}" stroke-width="2"/>'
    return f'<svg class="keys" viewBox="0 0 428 104">{out}</svg>'
page("In tune", "Rooms do not know what key you are in. You can tell them", f'''<div class="two tune"><div>{P(W.tuning, "lead")}{keys([2, 6, 9, 1])}<p class="cap">The water tank, tuned to D, Major 7: D, F sharp, A and C sharp.</p>
<h3>Chords</h3><div class="chips">{"".join(f'<b>{c["name"]}</b>' for c in chords)}</div></div><div class="stack">{card(img("untuned"), "Before", "4 metres wide, which is nearly an F. Nobody chose that.")}{card(img("tuned"), "After", "The same tank, with its walls moved a little, so that each one sings a note of the chord.")}</div></div>''')

page("Things to play it through", "Click a speaker or microphone in the room to change it", f'<h2 class="band">Speakers</h2><div class="grid g8 bits">' + "".join(card(img(f"speaker{i}"), s["name"], s["blurb"]) for i, s in enumerate(speakers)) + '</div><h2 class="band">Microphones</h2><div class="grid g8 bits seven">' + "".join(card(img(f"mic{i}"), s["name"], s["blurb"]) for i, s in enumerate(microphones)) + "</div>")

def curve(t, takes, w=330, h=128, floor=-60):
    pts = []
    for i in range(91): at = i / 10; k = min(int(at), 8); pts.append((i / 90 * w, h - 6 - (h - 12) * (1 - min(1, max(0, (6 - takes * (t[k] + (t[k + 1] - t[k]) * (at - k))) / (6 - floor))))))
    return "M" + "L".join(f"{x:.1f} {y:.1f}" for x, y in pts)
phone = [a + b for a, b in zip(speakers[3]["tone"], microphones[0]["tone"])]
chart = f'<svg class="chart" viewBox="-6 -4 342 160"><rect x="0" y="0" width="330" height="128" rx="5" fill="{NIGHT}" stroke="{INK}" stroke-width="2.6"/>' + "".join(f'<path d="{curve(phone, n)}" fill="none" stroke="{c}" stroke-width="3.4" stroke-linejoin="round"/>' for n, c in ((1, CREAM), (2, MUST), (4, "#e8824a"), (8, TOM))) + "".join(f'<text x="{x}" y="146">{t}</text>' for x, t in ((14, "31 Hz"), (110, "250"), (183, "1k"), (257, "4k"), (314, "16k"))) + "</svg>"
key = "".join(f'<b style="background:{c}">{t}</b>' for t, c in (("take 1", CREAM), ("take 2", MUST), ("take 4", "#e8824a"), ("take 8", TOM)))
wear = lambda m: ", ".join(x for x in ["crunch" if m["drive"] >= 2 else "", "hiss" if -50 <= m["hissDb"] else "", "wobble" if m["wowMs"] >= .6 else "", f'{m["bits"]}-bit grit' if m["bits"] else ""] if x) or "very little"
page("Things to keep it on", "Whatever they do, they do again on every take", f'''<div class="two mach"><div class="grid g2">{"".join(card("", m["name"], m["blurb"] + ("" if m["name"].startswith("Perfect") else "<span>Adds " + wear(m) + "</span>")) for m in machines)}</div>
<div class="panel"><h2>It adds up</h2>{P(W.gear)}{chart}<div class="key">{key}</div><p class="cap">What a telephone lets through, from low notes to high.</p></div></div>''')

page("The tape", "What it catches, and how it goes from one take to the next", '<div class="grid g2 list">' + "".join(card("", a, b) for a, b in W.tape) + "</div>")

def reel(p):
    a = -2.35 + p * 4.7; s, c = math.sin(a), math.cos(a); o = 30
    arc = lambda q: f"{38 * math.sin(q):.1f} {-38 * math.cos(q):.1f}"
    return f'<svg viewBox="-44 -44 88 88"><path d="M{arc(-2.35)}A38 38 0 1 1 {arc(2.35)}" fill="none" stroke="{INK}" stroke-opacity=".55" stroke-width="5"/><path d="M{arc(-2.35)}A38 38 0 {int(p * 4.7 > math.pi)} 1 {arc(a)}" fill="none" stroke="{MUST}" stroke-width="5"/><circle r="{o}" fill="{CREAM}" stroke="{INK}" stroke-width="2.6"/><circle r="{o * (.52 + .36 * p):.1f}" fill="#7a4630"/><circle r="{o * .42}" fill="{CREAM}" stroke="{INK}" stroke-width="2"/><path d="M{o * .42 * s:.1f} {-o * .42 * c:.1f}L{o * .97 * s:.1f} {-o * .97 * c:.1f}" stroke="{INK}" stroke-width="8"/><path d="M{o * .46 * s:.1f} {-o * .46 * c:.1f}L{o * .95 * s:.1f} {-o * .95 * c:.1f}" stroke="{TOM}" stroke-width="4.4"/></svg>'
page("Tape, live, and the other knobs", "Two ways to use it, and six things that are true in both", '<div class="grid g2 how">' + "".join(card("", a, b, f"h{i}") for i, (a, b) in enumerate(W.how)) + '</div><div class="grid g3 reels">' + "".join(f'<div class="reel">{reel(p)}<div><h3>{a}</h3><p>{b}</p></div></div>' for (a, b), p in zip(W.knobs, (.38, .5, .25, .7, 1, .67))) + '</div><p class="foot">Double-click a knob to put it back where it started. Hold the mouse over anything and it will tell you what it does.</p>')

page("The shelf", "Every take is kept, in a box, with its number on", f'<div class="wide shelfpic">{img("shelf")}</div><div class="two shelfy"><div class="grid g2">{"".join(card("", a, b) for a, b in W.keep)}</div><div class="panel big">{img("shelf-big")}<h2>Reading a box</h2><p>The little waveform is that take. Watch it go from lumps, which are words, to one long smear, which is the room.</p><p>The box that sticks up is the one you can hear. The flag is the last take. If the boxes go dull, the room has changed and they are being made again.</p></div></div><h2 class="band names">{len(presets)} presets to start with</h2><div class="chips all">{"".join("<b>" + p["name"] + "</b>" for p in presets)}</div>')

page("Six things to try", "Each of these is also a preset, if you are in a hurry", '<div class="grid g3 rec">' + "".join(f'<div class="card r{i}"><div class="txt"><h3>{a}</h3><em>{b}</em><ul>{"".join(f"<li>{x}</li>" for x in c)}</ul><p class="pre">Preset: <b>{d}</b></p></div></div>' for i, (a, b, c, d) in enumerate(W.tries)) + "</div>")

pages.append(f'''<section class="page back">{stars}<u class="moon"></u><div class="backtext"><h1>Is it real?</h1>{P(W.back)}<p>There is a version you can play with in a web browser, at <b class="url">again-and-again.allmyfriendsaresynths.com</b>.</p><div class="small">{P(W.small)}</div></div><div class="tapes one">{img("tape32")}</div><p class="end">Please rewind.</p></section>''')
if len(pages) != total: sys.exit(f"{len(pages)} pages, not {total}")

css = (Path(__file__).parent / "manual.css").read_text()
if __name__ == "__main__":
    tables.write_js(); web.write()
    if "--web" in sys.argv: sys.exit()
    draw(); html = work / "manual.html"
    html.write_text(f'<!DOCTYPE html><html lang="en"><meta charset="utf-8"><title>Again and Again: The Owner\'s Manual</title><style>{css}</style><body>{"".join(pages)}</body></html>')
    chrome = os.environ.get("CHROME", "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"); pdf = root / "docs/Again-and-Again-Manual.pdf"
    subprocess.run([chrome, "--headless", "--disable-gpu", f"--user-data-dir={work / 'chrome'}", "--no-pdf-header-footer", f"--print-to-pdf={pdf}", html.as_uri()], check=True, stderr=subprocess.DEVNULL, timeout=120)
    images = root / "docs/images"; images.mkdir(exist_ok=True)
    for n in ["window-tank"]: shutil.copyfile(art / f"{n}.png", images / f"{n}.png")
    shutil.copyfile(art / "window.png", root / "docs/again-and-again.png")
    site = root / "site/art"; site.mkdir(exist_ok=True); sips = lambda *a: subprocess.run(["sips", *map(str, a)], check=True, stdout=subprocess.DEVNULL)
    sips("-s", "format", "jpeg", "-s", "formatOptions", 82, "--resampleWidth", 1400, art / "window.png", "--out", site / "window.jpg"); sips("--resampleWidth", 880, art / "logo.png", "--out", site / "logo.png"); sips("--resampleWidth", 144, art / "icon0.png", "--out", site / "icon.png")
    (root / "site/sentence.json").write_text('{"long":' + (art / "long.json").read_text() + ',"short":' + (art / "short.json").read_text() + "}")
    print(f"{len(pages)} pages, {pdf.stat().st_size / 1e6:.1f} MB")
