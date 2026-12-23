#!/usr/bin/env python3
"""Makes the online manual, docs/index.html, with its pictures and sounds in docs/site.

    cmake --build build --target Art Clips
    python3 tools/manual/web.py [work folder]          everything
    python3 tools/manual/web.py [work folder] --page   only the page, keeping the pictures and sounds

The words, names and pictures come from build.py, so the PDF and the page agree. The sounds are the plugin's own.
Needs ffmpeg and numpy. To look at it: python3 -m http.server -d docs
"""
import sys
only_page = "--page" in sys.argv
if only_page: sys.argv.remove("--page")
import html, json, math, re, shutil, subprocess, wave
from concurrent.futures import ThreadPoolExecutor
import build as b

out = b.root / "docs"; site = out / "site"
label = b.version; tag = "v" + label.replace(" ", "-")
repo = "https://github.com/clickysteve/garden-hose"
download = f"{repo}/releases/download/{tag}/Garden_Hose_{label.replace(' ', '_')}.pkg"

# ---------------------------------------------------------------- sounds
clips = {"dry": None}
for t in range(9):
    for f in range(12): clips[f"h{t}f{f}"] = f"typeA={t} typeB={t} lengthA=25 lengthB=37 sockA=30 sockB=30 fill={f} speaker=13 mic=2 mix=60"
for i in range(len(b.presets)): clips[f"preset{i}"] = f"preset={i}"
for i in range(14):
    clips[f"speaker{i}"] = f"plumbing=0 typeA=1 sockA=85 mix=100 speaker={i} mic=2"
    clips[f"mic{i}"] = f"plumbing=0 typeA=1 sockA=85 mix=100 speaker=13 mic={i}"
for i in range(4): clips[f"weather{i}"] = f"typeA=7 typeB=2 lengthA=25 lengthB=37.5 sync=45 sockA=5 sockB=5 speaker=13 mic=2 mix=50 garden=85 weather={i}"
for i in range(5): clips[f"plumb{i}"] = f"typeA=0 typeB=2 lengthA=110 lengthB=190 sockA=60 sockB=60 speaker=13 mic=2 mix=50 plumbing={i}"
one = "plumbing=0 typeA=0 speaker=13 mic=2 mix=60"
clips |= {"long": f"{one} lengthA=560 sockA=80", "holes": f"{one} lengthA=420 sockA=80 holesA=4 hole1A=20 hole2A=45 hole3A=62 hole4A=81",
          "kink": f"{one} lengthA=60 sockA=20 kinkA=85", "nosock": f"{one} typeA=7 sockA=0", "sock": f"{one} typeA=7 sockA=100",
          "thin": f"{one} sockA=40 boreA=0.25", "fat": f"{one} sockA=40 boreA=4", "boot": f"{one} typeA=5 speaker=8 mic=6 boot=3 drive=6 mix=80"}

def loop(path, sr=48000):
    """Two bars at 120: a kick, a snare, a hat and a plucked tune, with gaps to hear the hose in."""
    import numpy as np
    r = np.random.RandomState(4); y = np.zeros(4 * sr)
    def put(at, s, g):
        i = int(at * sr); s = s[:len(y) - i]; y[i:i + len(s)] += g * s
    t = np.arange(int(.35 * sr)) / sr
    kick = np.sin(2 * np.pi * (48 * t + 9 * (1 - np.exp(-t * 30)) / 1.6)) * np.exp(-t * 11)
    noise = r.randn(len(t)); bright = np.diff(noise, prepend=0)
    snare = (.6 * noise * np.exp(-t * 24) + .6 * np.sin(2 * np.pi * 190 * t) * np.exp(-t * 28))
    hat = bright * np.exp(-t * 70)
    def pluck(hz, secs=.8):
        n = int(sr / hz); d = r.uniform(-1, 1, n); d = (d + np.roll(d, 1)) / 2; o = np.zeros(int(secs * sr))
        for i in range(0, len(o), n): k = min(n, len(o) - i); o[i:i + k] = d[:k]; d = .497 * (d + np.roll(d, 1))
        return o * np.exp(-np.arange(len(o)) / sr * 2.5)
    for at in (0, .75, 2, 2.25): put(at, kick, .8)
    for at in (.5, 1.5, 2.5, 3.25): put(at, snare, .32)
    for at in (.25, 1, 1.25, 1.75, 2.75, 3): put(at, hat, .12)
    for at, m in ((0, 50), (.25, 57), (.75, 62), (1.25, 65), (2, 48), (2.25, 60), (2.75, 64), (3.25, 57)): put(at, pluck(440 * 2 ** ((m - 69) / 12)), .5)
    y *= .8 / abs(y).max()
    with wave.open(str(path), "wb") as w: w.setparams((1, 2, sr, 0, "NONE", "")); w.writeframes((y * 32767).astype("<i2").tobytes())

def run(*a): subprocess.run([str(x) for x in a], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
def record():
    wavs = b.work / "clips"; shutil.rmtree(wavs, ignore_errors=True); wavs.mkdir(parents=True)
    dest = site / "sound"; shutil.rmtree(dest, ignore_errors=True); dest.mkdir(parents=True)
    loop(wavs / "dry.wav")
    todo = [f"{k} {v}" for k, v in clips.items() if v]; jobs = []
    for i in range(6):
        (b.work / f"clips{i}").write_text("\n".join(todo[i::6]))
        jobs.append(subprocess.Popen([str(b.root / "build/Clips"), str(wavs / "dry.wav"), str(wavs), str(b.work / f"clips{i}")], cwd="/", stdout=open(b.work / f"clips{i}.log", "w")))
    if any([j.wait() for j in jobs]) or len(list(wavs.glob("*.wav"))) != len(clips): sys.exit("some sounds did not record")
    with ThreadPoolExecutor(6) as ex: list(ex.map(lambda k: run("ffmpeg", "-y", "-i", wavs / f"{k}.wav", "-b:a", "80k", "-joint_stereo", "1", "-map_metadata", "-1", dest / f"{k}.mp3"), clips))

# ---------------------------------------------------------------- pictures
sizes = {"logo": 1100, "window": 2000, "cover": 2400, "anatomy": 2000, "weather-": 1000, "coil": 220, "fill": 560, "speaker": 440, "mic": 300}
def shrink():
    dest = site / "art"; shutil.rmtree(dest, ignore_errors=True); dest.mkdir(parents=True)
    def go(p):
        w = next((v for k, v in sizes.items() if p.stem.startswith(k)), 760)
        run("ffmpeg", "-y", "-i", p, "-vf", f"scale='min({w},iw)':-2:flags=lanczos", "-c:v", "libwebp", "-quality", "86", dest / f"{p.stem}.webp")
    with ThreadPoolExecutor(6) as ex: list(ex.map(go, [p for p in b.art.glob("*.png") if p.stem not in ("rack", "window-rain", "window-night")]))
    run("ffmpeg", "-y", "-i", b.art / "window.png", "-vf", "scale=1200:-2", "-q:v", "4", dest / "share.jpg")

# ---------------------------------------------------------------- the page
colours = ["#3f9a4d", "#dfeee6", "#f7f4ea", "#4aa3cf", "#8c9197", "#e3a33a", "#b9e3ee", "#d07a45", "#6b5a52"]
def rows(what, n):   # name, then the first numbers of each line, straight from the engine
    i = b.engine.index(f"{what}()\n"); text = b.engine[i:b.engine.index("\n}", i)]
    return [[float(x) for x in re.findall(r"-?\d+\.?\d*(?:e-?\d+)?", m)[:n]] for m in re.findall(r'\{ "[^"]+",(?:\s*"[^"]*",)?([^{]*)', text)]
H = rows("hoseTypes", 7); F = rows("fillings", 4)
assert len(H) == 9 and len(F) == 12 and H[7][5] == 117 and F[3][2] == 1480 and F[1][0] == 972
data = dict(hoses=[dict(n=b.hoses[i], blurb=b.blurbs[i], extra=b.extra[i], bore=H[i][0], stiff=H[i][5], wall=H[i][6], c=colours[i]) for i in range(9)],
            fills=[dict(n=b.fillings[i], say=b.say[i], v=F[i]) for i in range(12)])

more = ["The whole hose in one place: how late it is, how long it is, and the note if it is cut to one.",
 "Thirty-seven to start with. SAVE keeps your own at the top of the menu.",
 "It appears when you change a preset. Click it to put the preset back as it was.",
 "Drag it up to warm the air. Warm air is faster, so the delay gets shorter. Double-click for a normal day.",
 "Click any cloud to choose a fine day, rain, a storm or a still night.",
 "Changes the hoses round: which goes first, which ear, or which is nearer.",
 "Two hoses nobody has thought of. Right-click to go back, up to 30 times.",
 "Hold it down to stand on both hoses. Right-click to have it stomp in time.",
 "Click one for all fourteen, from a subwoofer to a birthday card.",
 "Click to change it. Drag it to make the hose longer or shorter.",
 "The menus. Speaker, microphone, filling and plumbing. SPLIT A / B gives each hose its own.",
 "The hose controls work on whichever one is lit.",
 "The rack. Click one to swap the material and keep everything else.",
 "Length, fatness, sock, kink and where it is, and holes, for the lit hose.",
 "The taps on the right work on both hoses at once.",
 "The same boot, for people who prefer buttons."]
look = [(580,50),(925,28),(870,58),(905,90),(1010,58),(36,268),(1038,282),(1010,370),(80,385),(925,385),(300,480),(150,518),(250,565),(250,655),(790,600),(1030,660)]   # what each number points at
def pic(name, alt="", cls="", lazy=True): return f'<img src="site/art/{name}.webp" alt="{html.escape(alt)}"{f" class={cls}" if cls else ""}{" loading=lazy" if lazy else ""}>'
def play(clip, name, text="Listen"): return f'<button class="play" data-clip="{clip}" data-name="{html.escape(name)}" aria-pressed="false"><i></i><span>{text}</span></button>'
def tile(clip, name, picture, cls=""): return f'<button class="tile {cls}" data-clip="{clip}" data-name="{html.escape(name)}" aria-pressed="false">{picture}<b>{name}</b></button>'
def hedge(colour="#4f7a43"): return b.hedge(1123, colour)
def card(picture, title, text, listen=""): return f'<article class="card"><div class="pic">{picture}</div><div class="txt"><h3>{title}</h3><p>{text}</p>{listen}</div></article>'
links = [("try", "Try a hose"), ("window", "The garden"), ("how", "How it works"), ("mess", "Messing about"), ("ends", "Ends"), ("two", "Two hoses"), ("cut", "Cut to measure"), ("weather", "Weather"), ("taps", "Taps"), ("presets", "Presets"), ("recipes", "Things to try")]

stomp_note = "Hold it down to stand on both hoses. <b>Right-click</b> it to have it stomp in time."
body = f'''
<a class="skip" href="#try">Skip to the manual</a>
<header class="hero"><div class="wrap">{pic("logo", "Garden Hose", "logo", False)}
<h1>The owner&rsquo;s manual</h1><p class="tag">Sound goes in. Sound comes out later.</p>
<p class="lead">A delay, doubler and resonator made of hose, after the 1971 Cooper Time Cube. Everything on this page that makes a noise is a recording of the plugin.</p>
<p class="go"><a class="btn red" href="{download}">Download for Mac</a>{play("preset0", "Hardware Store Trip", "Hear a hose")}</p>
<p class="fine">Version {label}. Free and open source. Audio Unit, VST3 and CLAP, for macOS 12 or later.<br><a href="Garden-Hose-Manual.pdf">Manual as a PDF</a> &middot; <a href="{repo}">Source on GitHub</a> &middot; <a href="{repo}/releases">All versions</a></p></div>
<div class="sun" aria-hidden="true">{"<i></i>" * 12}<b></b></div>{hedge()}<div class="lawn">{pic("cover", "Two hoses on a lawn, with a speaker at one end and a microphone at the other", "", False)}</div></header>
<nav aria-label="Chapters"><div>{"".join(f'<a href="#{a}">{t}</a>' for a, t in links)}</div><i id="flow"></i></nav>
<main>
<section id="try"><div class="wrap"><h2>Try a hose</h2><p class="sub">Pick one, fill it with something, and listen.</p>
<div class="bench"><div class="stage"><svg id="pipe" viewBox="0 24 760 206" role="img" aria-label="A hose with a speaker on the left and a microphone on the right"></svg>
<div class="sign" aria-live="polite"><b id="late"></b><span id="lateof"></span></div></div>
<div class="side"><h3 id="hname"></h3><p id="hsay"></p><p id="fsay"></p>
<button class="play big" id="benchplay" data-clip="h0f0" data-name="" aria-pressed="false"><i></i><span>Listen to it</span></button>
<p class="fine">Recorded with two of these, 25 and 37 feet long. The sliders change the sums, not the recording.</p></div></div>
<h3 class="ask">Which hose?</h3><div class="racks" id="racks" role="group" aria-label="Which hose">{"".join(f'<button data-hose="{i}" aria-pressed="false">{pic(f"coil{i}")}<b>{n}</b></button>' for i, n in enumerate(b.hoses))}</div>
<h3 class="ask">What is in it?</h3><div class="chips" id="fills" role="group" aria-label="What is in it">{"".join(f'<button data-fill="{i}" aria-pressed="false">{n}</button>' for i, n in enumerate(b.fillings))}</div>
<div class="sliders"><label for="len"><b>Length</b><output id="lenout" for="len"></output><input type="range" id="len" min="0" max="1000" value="375"></label>
<label for="temp"><b>The sun</b><output id="tempout" for="temp"></output><input type="range" id="temp" min="-10" max="50" value="20"></label>
<div class="units" role="group" aria-label="Units"><button data-unit="ft" aria-pressed="true">Feet</button><button data-unit="m" aria-pressed="false">Metres</button></div></div>
</div></section>

<section id="window" class="skyish"><div class="wrap"><h2>The whole garden</h2><p class="sub">Press a number to see what it does.</p>
<div class="map"><div class="shot">{pic("window", "The Garden Hose window")}{"".join(f'<button class="dot" data-spot="{i}" style="left:{x/10.8:.2f}%;top:{y/7.16:.2f}%" aria-label="{html.escape(b.legend[i][0])}">{i+1}</button>' for i, (x, y) in enumerate(b.spots))}</div>
<div class="tells"><div id="zoom" aria-hidden="true"></div><div class="tell" id="tell" aria-live="polite"></div><div class="step"><button id="prev">Back</button><button id="next">Next</button></div></div></div></div></section>

<section id="how"><div class="wrap"><h2>How it works</h2><p class="sub">Tape a speaker to one end of a hose and a microphone to the other. It takes a moment to get through, and it comes out smelling of hose.</p>
<div class="scroll"><div class="anat">{pic("anatomy", "A hose from speaker to microphone, with a hole, a peg and a sock")}{"".join(f'<b class="dot" style="left:{x}%;top:{y}%">{i+1}</b>' for i, (x, y) in enumerate([(10.5,24),(29.5,88),(51.8,9),(41,88),(90.6,91),(95.6,38)]))}</div></div>
<ol class="facts"><li><b>Speaker and funnel.</b> What you play goes in here. A good speaker is clean. A birthday card is not.</li><li><b>Hole.</b> Lets some sound out early, so you hear extra echoes before the main one.</li><li><b>Clothes peg.</b> Pinches the hose. Sound bounces off the pinch both ways, and hisses as it squeezes through.</li><li><b>Hose.</b> About a foot for every millisecond. The walls soak up the highs, so longer and thinner is duller.</li><li><b>Sock.</b> Stops sound echoing back up the hose. Take it out and the hose rings.</li><li><b>Microphone.</b> Hears what is left. Fourteen to choose from, one of which is a tin of beans.</li></ol>
<div class="sum" id="sum"></div></div></section>

<section id="mess" class="lawnish"><div class="wrap"><h2>Messing about with it</h2><p class="sub">Most of this happens in the garden, not on the knobs.</p><div class="grid three">
{card(pic("long", "", "whole"), "Length", "Drag a hose, or the microphone, right for more. Hold Shift for fine moves. From one foot to a mile, or ten seconds. Or type <b>25 ft</b> or <b>7.6 m</b>.", play("long", "560 feet of garden hose", "560 feet"))}
{card(pic("holes"), "Holes", "Click a hose to poke one, up to eight. Drag it along to move that echo. Double-click it, or pull it right off, to patch it.", play("holes", "Four holes", "Four holes"))}
{card(pic("kink"), "Kink", "Drag the peg along the hose to move the pinch, and down to pinch harder. Double-click to take it off.", play("kink", "A hard pinch", "A hard pinch"))}
{card('<div class="pair">' + pic("nosock") + pic("sock") + "</div>", "Sock", "Take it out for ringing pipes. Stuff it in for a clean, single echo, like the 1971 box.", play("nosock", "Copper, no sock", "Out") + play("sock", "Copper, sock in", "In"))}
{card('<div class="pair">' + pic("thin") + pic("fat") + "</div>", "Fatness", "Thin hoses lose their highs to the walls. Fat ones let the highs rattle from side to side.", play("thin", "A thin hose", "Thin") + play("fat", "A fat hose", "Fat"))}
{card(pic("stomp"), "The boot", stomp_note, play("boot", "Stomping in time", "In time"))}</div></div></section>

<section id="ends"><div class="wrap"><h2>Things to tape to the ends</h2><p class="sub">Press one to hear it on its own, down 25 feet of clean lab tubing.</p>
<h3 class="ask">Speakers</h3><div class="tiles">{"".join(tile(f"speaker{i}", n, pic(f"speaker{i}")) for i, n in enumerate(b.speakers))}</div>
<h3 class="ask">Microphones</h3><div class="tiles mics">{"".join(tile(f"mic{i}", n, pic(f"mic{i}")) for i, n in enumerate(b.mics))}</div></div></section>

<section id="two" class="skyish"><div class="wrap"><h2>Two hoses are better</h2><p class="sub">Here A is 110 feet of garden hose and B is 190 feet of PVC pipe. Headphones help.</p><div class="grid five plumb">
{"".join(card(b.plumb(i), n, t, play(f"plumb{i}", n)) for i, (n, t) in enumerate([("One hose", "Just the front one, in the middle."), ("Side by side", "One in each ear. Two slightly different lengths make a wide double."), ("End to end", "A pours into B. The join leaks, so you hear A early, until you TIDY UP."), ("Middle and sides", "One in the middle, the other spread out around it."), ("Both at once", "The front one up close, the back one further off.")]))}</div>
<div class="grid two">{card(pic("split"), "Split A / B", "Normally both hoses share a speaker, a microphone and a filling. Press <b>SPLIT A / B</b> and each has its own: bees in one, honey in the other. The menus then follow the <b>HOSE A</b> and <b>HOSE B</b> tabs.")}
{card(pic("arrows", "", "small"), "Swap", "Click the arrows between the hoses to change them round. End to end, the other one goes first. Side by side, they change ears. Both at once, the far one comes close.")}</div></div></section>

<section id="cut"><div class="wrap"><h2>Cut to measure</h2><p class="sub">CUT TO does these sums for you. They use the hose, filling and sun you chose <a href="#try">at the top</a>: <b id="cutwith"></b>.</p><div class="grid two">
<div class="panel"><h3>To the beat</h3><p>Hose A is cut so that its echo lands on the beat, and hose B stays in proportion. It follows your song&rsquo;s tempo.</p>
<label class="tempo" for="bpm"><b>Tempo</b><input type="number" id="bpm" min="20" max="400" value="120" inputmode="numeric"></label>
<div class="chips" id="beats" role="group" aria-label="Note length"></div><p class="answer" id="beatsay" aria-live="polite"></p></div>
<div class="panel"><h3>To a note</h3><p>Any note from C1 to B5. The hose is cut to ring at that pitch. Play a drum loop into it and the drums sing. <b>SOCK</b> sets how long.</p>
<div class="scroll" id="keybox"><div id="keys" role="group" aria-label="Notes, C1 to B5"></div></div><p class="answer" id="notesay" aria-live="polite"></p>
{play(f"preset{b.presets.index('Copper in D')}", "Copper in D", "Hear copper in D")}</div></div></div></section>

<section id="weather" class="night"><div class="wrap"><h2>The garden</h2><p class="sub">The microphone is outside. GARDEN sets how much of outside you hear.</p>
<div class="sky"><div class="view">{pic("weather-fine", "", "", True)}</div><div><div class="chips" id="skies" role="group" aria-label="Weather">{"".join(f'<button data-sky="{i}" aria-pressed="false">{n}</button>' for i, n in enumerate(["Fine day", "Rain", "Storm", "Still night"]))}</div><p id="skysay" aria-live="polite"></p>
<button class="play" id="skyplay" data-clip="weather0" data-name="Fine day" aria-pressed="false"><i></i><span>Listen</span></button>
<p class="fine">Click any cloud to change the weather. If GARDEN is at zero, it opens the door a little so that you can hear it.</p></div></div></div></section>

<section id="taps" class="shed"><div class="wrap"><h2>The taps</h2><p class="sub">These work on both hoses at once. Double-click one to put it back where it started.</p><dl>{"".join(f"<div><dt>{a}</dt><dd>{t}</dd></div>" for a, t in b.knobs)}</dl></div></section>

<section id="presets"><div class="wrap"><h2>{len(b.presets)} presets</h2><p class="sub">Press one to hear it.</p><div class="chips tight">{"".join(f'<button data-clip="preset{i}" data-name="{html.escape(n)}" aria-pressed="false">{n}</button>' for i, n in enumerate(b.presets))}</div>
<div class="grid three">{card(pic("drip", "", "whole"), "The drip", "Change a preset and it springs a leak. Click the drip, or pick the preset again, to put it back as it was. No drip means nothing has changed.")}
{card(pic("clover", "", "small"), "The four-leaf clover", "Click it for two hoses nobody has thought of. It listens first, so it avoids the silent ones. <b>Right-click</b> to go back, up to 30 times. MIX, LEVEL, WIDTH, CUT TO, GARDEN, the weather and the boot stay as you set them.")}
<article class="card must"><div class="txt"><h3>Saving your own</h3><p>Press SAVE and give it a name. Yours go at the top of the menu, which can also delete them.</p><p>Each one is a small file in your home folder, in <b>Library / Audio / Presets / AMFAS / Garden Hose</b>. Copy them to share them.</p></div></article></div></div></section>

<section id="recipes" class="skyish"><div class="wrap"><h2>Six things to try</h2><p class="sub">Each of these is also a preset, if you are in a hurry.</p><div class="grid three rec">
{"".join(f'<article class="card r{i}"><div class="txt"><h3>{a}</h3><p>{f}</p><ul>{"".join(f"<li>{x}</li>" for x in c)}</ul>{play(f"preset{b.presets.index(d)}", d, d)}</div></article>' for i, (a, f, c, d) in enumerate(b.rec))}</div></div></section>
</main>
<footer class="night"><div class="wrap"><div class="end"><div><h2>Get a hose</h2><ol><li>Download the installer and open it.</li><li>Restart your music software.</li><li>Look under AMFAS. It is an effect, so put it on something.</li></ol>
<p class="go"><a class="btn red" href="{download}">Download for Mac</a><a class="btn" href="{repo}">Source on GitHub</a><a class="btn" href="Garden-Hose-Manual.pdf">Manual as a PDF</a></p>
<p class="fine">This is a beta, so settings and sounds may still change. Problems and ideas are welcome in <a href="{repo}/issues">Issues</a>.</p></div>
<div><h2>Where it came from</h2><p>Duane H. Cooper and Bill Putnam put sound down a coiled plastic tube and sold the box as the Cooper Time Cube. Sylvia Massy does it with a small amp, a funnel, an old lavalier microphone and 25 feet of hose from the hardware store.</p>
<p>The delays, losses and echoes start from real physics and are then exaggerated until you can hear them. The bees are not from real physics.</p>
<p class="fine">By <a href="https://allmyfriendsaresynths.com">AMFAS</a>. Free software under the <a href="{repo}/blob/main/LICENSE">GNU AGPLv3</a>, built with JUCE. Not connected with Universal Audio, or with Sylvia Massy, or with any bees.</p></div></div>
<p class="coil">Please coil neatly after use.</p></div></footer>
<div class="bar" id="bar" hidden><button id="stop">Stop</button><div><b id="barname"></b><div class="track"><i id="track"></i></div></div><button id="dry" aria-pressed="false">Without the hose</button></div>
<p class="sr" id="oops" role="alert"></p>'''

here = b.Path(__file__).parent
page = f'''<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Garden Hose: the owner's manual</title>
<meta name="description" content="A hose delay plugin for Mac. Try nine hoses, twelve fillings and {len(b.presets)} presets in your browser, then download it free.">
<meta property="og:title" content="Garden Hose"><meta property="og:description" content="Sound goes in. Sound comes out later."><meta property="og:type" content="website">
<meta property="og:url" content="https://garden-hose.allmyfriendsaresynths.com/"><meta property="og:image" content="https://garden-hose.allmyfriendsaresynths.com/site/art/share.jpg"><meta name="twitter:card" content="summary_large_image">
<meta name="theme-color" content="#bfdccf"><link rel="icon" href="site/art/coil0.webp"><style>
{(here / "web.css").read_text()}</style></head><body>{body}
<script>const G={json.dumps(dict(data, legend=b.legend, more=more, spots=look), separators=(",", ":"))};
{(here / "web.js").read_text()}</script></body></html>
'''
if __name__ == "__main__":
    if not only_page:
        b.draw(); shrink(); record()
    (out / "index.html").write_text(page); (out / ".nojekyll").touch()
    print(f"docs/index.html, {sum(f.stat().st_size for f in site.rglob('*') if f.is_file()) / 1e6:.1f} MB of pictures and sounds")
