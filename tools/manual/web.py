"""Makes site/index.html out of words.py. The moving parts are in site/app.js."""
import json, re
import words as W
from tables import *

art = root / "site/art"
def opts(names): return "".join(f"<option value={i}>{n}</option>" for i, n in enumerate(names))
def pick(id, label, names, tip=""): return f'<label class="pick" title="{tip}"><span>{label}</span><select data-id="{id}">{opts(names)}</select></label>'
def knob(id, label, tip=""): return f'<div class="knob" data-id="{id}" title="{tip}"><span id="k-{id}">{label}</span><div class="reel" role="slider" tabindex="0" aria-labelledby="k-{id}"></div><output></output></div>'
def toggle(id, label, tip=""): return f'<button class="btn toggle" data-toggle="{id}" aria-pressed="false" title="{tip}">{label}</button>'
def try_it(what, text): return f"<button class=\"btn try\" data-set='{json.dumps(what)}'>{text}</button>"
def card(title, text, more="", cls="", pic=""): return f'<div class="card {cls}">{pic}<div class="txt"><h3>{title}</h3><p>{text}</p>{more}</div></div>'
P = lambda ps, cls="": "".join(f'<p class="{cls}">{p}</p>' for p in ps)
def chapter(id, title, sub, body): return f'<section class="chapter" id="{id}"><div class="wrap"><h2>{title}</h2><p class="sub">{sub}</p>{body}</div></section>'

keys = ["Off", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
toy = f'''<section id="room" aria-label="The room">
<div class="wrap top"><div class="status" ><i class="lamp"></i><div><b class="take" >TAKE 0</b><p class="words" aria-live="polite">Tuning up...</p><p class="singing">&nbsp;</p></div></div>
<div class="presets"><div class="row"><button class="btn small" data-turn="-1" aria-label="Previous preset">&lt;</button><select id="preset" aria-label="Preset">{opts([p["name"] for p in presets])}</select><button class="btn small" data-turn="1" aria-label="Next preset">&gt;</button></div>
<div class="row"><select id="sound" aria-label="What to play into the room"><option value="drums">A drum machine</option><option value="box">A music box</option><option value="robot">A small robot</option><option value="claps">Three claps</option><option value="own" hidden>Your own</option></select><button class="btn" id="open">OPEN A FILE</button><input type="file" id="file" accept="audio/*" hidden></div></div></div>
<div class="picture"><canvas id="house" role="img" aria-label="Two rooms cut open at night. Someone sits in one, listening."></canvas><canvas id="reel" role="img" aria-label="A strip of tape with a sentence on it, which falls apart as the takes go by."></canvas><p class="hint">Drag the walls, the speaker or the microphone. Click the person, or the door.</p></div>
<div class="shelf" role="group" aria-label="Takes"></div>
<div class="wrap desk"><div class="transport"><button class="btn big" id="play">PLAY</button><button class="btn big" id="say"><i></i><span>SAY SOMETHING</span></button><button class="btn" id="top">FROM THE TOP</button>{toggle("hold", "HOLD THE REELS", "Puts a hand on the reels. The tape slows to a stop.")}{toggle("keepTime", "KEEP TIME", "Lines each take up with the start again, so rhythms stay sharp.")}{toggle("turnOver", "TURN IT OVER", "Turns the tape over before each take.")}<button class="btn" id="keep">KEEP THIS TAKE</button></div>
<div class="sides"><div class="side rooms"><div class="tabs" role="tablist"><button class="btn" role="tab" data-room="1">ROOM 1</button><button class="btn" role="tab" data-room="2">ROOM 2</button></div>
<div class="inner"><div class="rack">{"".join(f'<button class="place" data-place="{i}"><canvas width="96" height="80"></canvas><span>{p["name"]}</span></button>' for i, p in enumerate(places))}</div>
<div class="picks">{pick("route", "THE DOOR", [a for a, _ in W.routes])}{pick("key", "TUNE THE WALLS", keys)}{pick("chord", "TO", [c["name"] for c in chords])}</div>
<div class="knobs">{knob("width", "WIDTH")}{knob("depth", "DEPTH")}{knob("height", "HEIGHT")}{knob("sofas", "FURNITURE")}{knob("creep", "WALLS CREEP")}{knob("wander", "MIC WANDERS")}</div></div></div>
<div class="side"><div class="picks">{pick("speaker", "SPEAKER", [s["name"] for s in speakers])}{pick("mic", "MICROPHONE", [s["name"] for s in microphones])}{pick("machine", "TAPE MACHINE", [s["name"] for s in machines])}{pick("pace", "NEW TAKE", ["Skip to the last", "Every time round", "Every 2nd time", "Every 4th time"])}{pick("end", "AFTER THE LAST", ["Stay there", "Start again", "Walk back"])}</div>
<div class="knobs">{knob("takes", "TAKES")}{knob("splice", "SPLICE")}{knob("wear", "WEAR")}{knob("balance", "EVEN UP")}{knob("spread", "EARS APART")}{knob("level", "LEVEL")}</div></div></div>
<p class="fine" id="message" role="status"></p></div></section>'''

sums = '''<div class="sum" id="sum"><label>The room likes one note by <b><output id="db">3</output> dB</b><input type="range" id="like" min="0.5" max="6" step="0.5" value="3"></label><label>and you do it <b><output id="times">10</output> times</b><input type="range" id="often" min="1" max="32" value="10"></label><p>so it ends up <b id="total"></b> ahead. <span id="power"></span></p><svg id="bars" viewBox="0 0 640 130" role="img" aria-label="How far ahead that note is after each take"></svg></div>'''
walls_try = {"walls": ({"width": 1.4, "height": 2.0}, "Bring them in"), "mic": ({"spkX": 12, "spkY": 20, "micX": 80, "micY": 85}, "Move it far away"), "sofas": ({"sofas": 0}, "Empty the room"), "creep": ({"creep": 1.5, "takes": 20}, "Let them creep"), "wander": ({"wander": 80}, "Start nudging"), "clap": ({"clap": 1}, "Startle the cat")}
tape_try = {"New take": ({"pace": 0}, "Skip to the last"), "Splice": ({"splice": 100}, "Always melting"), "After the last": ({"end": 2}, "Walk back"), "Keep time": ({"keepTime": 1}, "Keep time"), "Turn it over": ({"turnOver": 1}, "Turn it over"), "Hold the reels": ({"hold": "toggle"}, "Hold, or let go"), "From the top": ({"top": 1}, "From the top"), "Passage": ({"say": 1}, "Say something")}
knob_try = {"Takes": ({"takes": 32}, "All 32"), "Even up": ({"balance": 0}, "Nobody corrects it"), "Wear": ({"wear": 100}, "Wear it out"), "Ears apart": ({"spread": 0}, "Ears together")}
gear_tabs = lambda kind, rows: f'<div class="gear" data-gear="{kind}">' + "".join(f'<button class="thing" data-n="{i}" aria-pressed="false">' + ("" if kind == "machine" else '<canvas></canvas>') + f'<b>{r["name"]}</b><span>{r["blurb"]}</span></button>' for i, r in enumerate(rows)) + "</div>"

piano = "".join(f'<button class="{"black" if len(k) > 1 else "white"}" data-key="{i}" aria-label="{k}"><span>{"" if len(k) > 1 else k}</span></button>' for i, k in enumerate(keys) if i)
chord_chips = "".join(f'<button data-chord="{i}">{c["name"]}</button>' for i, c in enumerate(chords))
preset_chips = "".join(f'<button data-preset="{i}">{p["name"]}</button>' for i, p in enumerate(presets))
place_cards = "".join(f'<button class="card placecard" data-place="{i}"><canvas></canvas><span class="txt"><b>{p["name"]}</b><span>{p["blurb"]} {W.place_notes[i]}</span><em>{p["w"]:g} &times; {p["d"]:g} &times; {p["h"]:g} m<br>rings for {p["ring"][4]:g} s</em></span></button>' for i, p in enumerate(places))

chapters = [
 chapter("story", "This is a room", "What is going on up there", f'<div class="two"><div><p class="lead">{W.lead}</p></div><div>{P(W.story)}</div></div>{sums}'),
 chapter("places", "Ten places", "Click one and it moves in upstairs", '<div class="grid places">' + "".join(f'<button class="card placecard" data-place="{i}"><canvas></canvas><span class="txt"><b>{p["name"]}</b><span>{p["blurb"]} {W.place_notes[i]}</span><em>{p["w"]:g} &times; {p["d"]:g} &times; {p["h"]:g} m<br>rings for {p["ring"][4]:g} s</em></span></button>' for i, p in enumerate(places)) + "</div>"),
 chapter("moving", "Moving things about", "Most of this happens in the picture, not on the knobs", '<div class="grid g3">' + "".join(card(a, b, try_it(*walls_try[k])) for k, a, b in W.moves) + "</div>"),
 chapter("door", "Two rooms and a door", "Click the door to choose who is recorded where", '<div class="grid g5">' + "".join(card(a, b, try_it({"route": k}, "Do that"), pic=f'<canvas class="road" data-road="{k}"></canvas>') for k, (a, b) in enumerate(W.routes)) + "</div>"),
 chapter("tune", "In tune", "Rooms do not know what key you are in. You can tell them", f'<div class="two"><div>{P(W.tuning)}<p>Press a key. Press it again to let the room go back to its own ideas.</p></div><div><div class="piano" role="group" aria-label="Tune the walls to">{piano}</div><div class="chips" data-chords>{chord_chips}</div><p id="walls-now"></p></div></div>'),
 chapter("gear", "Things to play it through", "And to catch it with, and to keep it on", f'<div class="two"><div>{P(W.gear)}<label class="after">After <b><output id="after">8</output> takes</b><input type="range" id="gear-takes" min="1" max="32" value="8"></label></div><div class="curve"><svg id="curve" viewBox="0 0 640 230" role="img" aria-label="What gets through, from low notes to high"></svg><p>What gets through the three things you have picked, before anybody evens it up.</p></div></div><h3 class="band">Speakers</h3>{gear_tabs("speaker", speakers)}<h3 class="band">Microphones</h3>{gear_tabs("mic", microphones)}<h3 class="band">Tape machines</h3>{gear_tabs("machine", machines)}'),
 chapter("tape", "The tape", "How it gets from one take to the next", '<div class="grid g3">' + "".join(card(a, b, try_it(*tape_try[a]) if a in tape_try else '<i class="only">In the plugin</i>') for a, b in W.tape) + "".join(card(a, b, try_it(*knob_try[a]) if a in knob_try else "") for a, b in W.knobs if a in knob_try) + "</div>"),
 chapter("tries", "Six things to try", "Each is one of the plugin&rsquo;s presets", '<div class="grid g3 rec">' + "".join(card(a, f"<em>{b}</em>", f'<ul>{"".join(f"<li>{x}</li>" for x in c)}</ul><button class="btn try" data-preset="{[p["name"] for p in presets].index(d)}">Set it up</button>', f"r{i}") for i, (a, b, c, d) in enumerate(W.tries)) + f'</div><h3 class="band">All {len(presets)}</h3><div class="chips">{preset_chips}</div>'),
 chapter("plugin", "Now put it on a track", "The page is the tape half of the plugin. The plugin has the rest", f'''<div class="two"><div>{"".join(card(a, b) for a, b in W.how)}</div><div><img class="shot" src="art/window.jpg" width="1400" height="1033" loading="lazy" alt="The Again and Again plugin window">
<p>An Audio Unit, VST3 and CLAP, for macOS 12 or later, on Apple silicon and Intel. It records in time with your song, works live, and drops takes straight into your project.</p><p class="links"><a class="btn big" href="https://github.com/clickysteve/again-and-again/releases/latest">DOWNLOAD FOR MAC</a><a class="btn big" href="Again-and-Again-Manual.pdf">THE MANUAL, ON PAPER (PDF)</a></p></div></div>'''),
 chapter("real", "Is it real?", "Mostly", f'<div class="two"><div>{P(W.back)}</div><div><p>This page makes its takes in your browser with the same sums as the plugin. Given the same recording, the two agree. Nothing you say or open leaves your computer.</p>{P(W.small[1:], "small")}<p class="small">Lettering in <a href="fonts/OFL.txt">Jost</a>, by the Jost Project Authors. <a href="https://github.com/clickysteve/again-and-again/blob/main/docs/HOW-IT-WORKS.md">How it works</a>, and where it cheats.</p></div></div>')]

desc = "Record it. Play it into a room. Record that. An audio effect, and a version you can play with here."
page = f'''<!DOCTYPE html>
<!-- Made by tools/manual/web.py. Do not edit. -->
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Again and Again</title>
<meta name="description" content="{desc}"><meta name="theme-color" content="#2e1a40"><link rel="canonical" href="https://again-and-again.allmyfriendsaresynths.com/">
<meta property="og:title" content="Again and Again"><meta property="og:description" content="{desc}"><meta property="og:type" content="website"><meta property="og:image" content="https://again-and-again.allmyfriendsaresynths.com/art/window.jpg"><meta name="twitter:card" content="summary_large_image">
<link rel="icon" href="art/icon.png"><link rel="preload" href="fonts/jost-latin-700-normal.woff2" as="font" type="font/woff2" crossorigin><link rel="stylesheet" href="style.css"></head><body>
<header class="wrap"><h1><img src="art/logo.png" width="880" height="104" alt="Again and Again"></h1><p>Record it. Play it into a room. Record that.</p><nav><a href="#story">What is this?</a><a href="#places">Rooms</a><a href="#gear">Equipment</a><a href="#tries">Things to try</a><a href="#plugin">Get the plugin</a><a href="Again-and-Again-Manual.pdf">Manual (PDF)</a></nav></header>
<main>{toy}{"".join(chapters)}</main>
<footer><div class="wrap"><p>Please rewind.</p><p class="small">Again and Again {version}, by <a href="https://allmyfriendsaresynths.com">AMFAS</a>. <a href="https://github.com/clickysteve/again-and-again">The source</a> is free, under the <a href="https://github.com/clickysteve/again-and-again/blob/main/LICENSE">GNU AGPLv3</a>.</p></div></footer>
<aside id="mini" hidden aria-label="Player"><button class="btn" id="mini-play">PLAY</button><b class="take">TAKE 0</b><input type="range" id="mini-take" min="0" max="12" value="0" aria-label="Go to a take"><span class="words"></span><a href="#room" aria-label="Back to the room"><canvas id="peep"></canvas></a></aside>
<noscript><p class="wrap">This page needs JavaScript to make a room. The <a href="Again-and-Again-Manual.pdf">manual</a> does not.</p></noscript>
<script type="module" src="app.js"></script></body></html>
'''
def write(): (root / "site/index.html").write_text(page)
