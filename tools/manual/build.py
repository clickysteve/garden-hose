#!/usr/bin/env python3
"""Makes docs/Garden-Hose-Manual.pdf and the README's pictures, drawing everything with the plugin's own code.

    cmake --build build --target Art
    python3 tools/manual/build.py [work folder]

Needs Google Chrome for the PDF. Set CHROME if it lives somewhere else.
"""
import math, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[2]
work = Path(sys.argv[1] if len(sys.argv) > 1 else tempfile.mkdtemp(prefix="gardenhose-manual-")).resolve()
art = work / "art"
version = re.search(r'GH_VERSION_LABEL "([^"]+)"', (root / "CMakeLists.txt").read_text())[1]
engine = (root / "Source/HoseEngine.h").read_text()
def names(what):
    i = engine.index(f"{what}()\n"); return re.findall(r'\{ "([^"]+)"', engine[i:engine.index("\n}", i)])
hoses, fillings, speakers, mics = map(names, ["hoseTypes", "fillings", "speakers", "microphones"])
presets = re.findall(r'\{ "([^"]+)",\s*\{', (root / "Source/Presets.h").read_text())
blurbs = re.findall(r'\{ "[^"]+",\s*"([^"]+)"', engine[engine.index("hoseTypes()\n"):])[:9]
assert (len(hoses), len(fillings), len(speakers), len(mics), len(blurbs)) == (9, 12, 14, 14, 9)

# ---------------------------------------------------------------- pictures
full, garden, lawn = "0,0,1080,716", "0,0,1080,424", "0,170,1080,254"
base = "preset=0 ownEnds=1 tidy=35"
nice = "preset=0 typeA=0 typeB=2 lengthA=60 lengthB=80 holesA=3 hole1A=22 hole2A=52 hole3A=78 sockA=50 sockB=50"
one = "preset=0 plumbing=0 lengthA=90 sockA=0"
shots = []
def shot(name, scale, area, settings=""): shots.append(f"{name} {scale} {area} {settings}")
shot("logo", 6, "logo")
for i in range(9): shot(f"coil{i}", 5, f"coil={i}")
shot("window", 2, full, nice)
shot("window-rain", 2, full, f"{base} typeA=7 typeB=2 lengthA=25 lengthB=37.5 sync=45 sockA=0 sockB=0 garden=75 weather=1")
shot("window-night", 2, full, f"{base} typeA=3 typeB=8 lengthA=60 lengthB=50 sockA=30 sockB=20 garden=60 weather=3 fill=11 fillB=7 speaker=7 mic=11 speakerB=11 micB=4 plumbing=4")
shot("cover", 3, lawn, "preset=0 typeA=0 typeB=3 lengthA=80 lengthB=110 speaker=1 mic=0 holesA=2 hole1A=30 hole2A=72")
shot("anatomy", 3, "8,262,960,162", "bare=1 preset=0 plumbing=0 typeA=0 lengthA=80 sockA=60 kinkA=45 kinkAtA=50 holesA=2 hole1A=27 hole2A=72")
for i, w in enumerate(["fine", "rain", "storm", "night"]): shot(f"weather-{w}", 5, "826,45,254,160", f"{base} typeA=7 typeB=2 lengthA=60 lengthB=80 garden=60 weather={i} speaker=13 speakerB=13")
for i in range(14):
    shot(f"speaker{i}", 4, "4,290,180,122", f"bare=1 {one} speaker={i}")
    shot(f"mic{i}", 4, "876,310,104,100", f"{one} mic={i}")
for i in range(12): shot(f"fill{i}", 3, "300,262,250,144" if i != 1 else "300,226,250,144", f"{one} typeA=0 boreA=2.6 fill={i} kinkAtA=95")
shot("nosock", 4, "850,300,132,122", one); shot("sock", 4, "850,300,132,122", f"{one} sockA=100")
shot("kink", 3, "400,300,264,144".replace("300,264,144", "278,264,144"), f"{one} kinkA=90 kinkAtA=50")
shot("holes", 3, "300,278,264,144", f"{one} typeA=2 holesA=3 hole1A=26 hole2A=38 hole3A=48 kinkAtA=95")
shot("thin", 3, "250,278,264,144", f"{one} boreA=0.25 kinkAtA=95"); shot("fat", 3, "250,278,264,144", f"{one} boreA=4 kinkAtA=95")
shot("stomp", 3, "400,262,264,144", f"{one} stomp=1")
shot("long", 3, "480,8,344,112", "preset=0 lengthA=5280 lengthB=300"); shot("tuned", 3, "480,8,344,112", f"{base} typeA=7 typeB=7 lengthA=25 lengthB=37.5 sync=45 sockA=0")
shot("drip", 4, "826,8,254,60", f"{nice} again=30 changed=1")
shot("clover", 6, "1008,250,62,62", nice); shot("arrows", 6, "8,243,54,54", nice)
shot("sun", 4, "850,56,110,108", nice); shot("sunhot", 4, "850,43,110,108", f"{nice} sun=41")
shot("rack", 3, "10,476,612,234", nice); shot("split", 3, "8,428,520,88", f"{base} fill=11 fillB=7")

def draw():
    tool = root / "build/Art"
    if not tool.exists(): sys.exit("build it first: cmake --build build --target Art")
    shutil.rmtree(art, ignore_errors=True); work.mkdir(parents=True, exist_ok=True)
    jobs = []
    for i in range(4):
        (work / f"list{i}").write_text("\n".join(shots[i::4]))
        jobs.append(subprocess.Popen([str(tool), str(art), str(work / f"list{i}")], cwd="/"))
    if any([j.wait() for j in jobs]) or len(list(art.glob("*.png"))) != len(shots): sys.exit("some pictures did not draw")

# ---------------------------------------------------------------- pages
def hedge(w, colour="#4f7a43", h=46):
    n = 24; step = w / n; d = f"M0 {h} L0 30 " + " ".join(f"Q{step*(i+.5):.1f} {-6 if i % 3 == 0 else 6} {step*(i+1):.1f} 30" for i in range(n)) + f" L{w} {h} Z"
    return f'<svg class="hedge" viewBox="0 -6 {w} {h+6}" preserveAspectRatio="none"><path d="{d}" fill="{colour}" stroke="#1f2d22" stroke-width="2.6"/></svg>'
def img(name, alt="", cls=""): return f'<img class="{cls}" src="art/{name}.png" alt="{alt}">'
pages = []
def page(title, sub, body, cls=""):
    n = len(pages) + 1
    pages.append(f'<section class="page {cls}"><header><h1>{title}</h1><p>{sub}</p><b class="num">{n}</b><i class="cl c1"></i><i class="cl c2"></i>{hedge(1123)}</header><main>{body}</main></section>')
def card(pic, title, text, cls=""): return f'<div class="card {cls}"><div class="pic">{pic}</div><div class="txt"><h3>{title}</h3><p>{text}</p></div></div>'

pages.append(f'''<section class="page cover">{img("logo", "Garden Hose", "logo")}
<h2>The Owner&rsquo;s Manual</h2><p class="tag">Sound goes in. Sound comes out later.</p><p class="ver">For version {version}</p>
<div class="sun">{'<i></i>' * 12}<b></b></div><i class="cl k1"></i><i class="cl k2"></i>{hedge(1123)}<div class="lawn">{img("cover")}</div></section>''')

page("Congratulations on your hose", "What you have bought, and how to turn it on", f'''
<div class="two"><div>
<p class="lead">Tape a speaker to one end of a garden hose. Tape a microphone to the other. Play something in. It takes a moment to get through, and it comes out smelling of hose.</p>
<p>Studios really did this. In 1971 it was sold in a box, the Cooper Time Cube, as a way to double a voice. The box had two settings. This has two hoses, nine kinds of hose, a mile of each, and bees.</p>
<p>It is a delay, a doubler and a resonator. It lives on a track, a send, or anything you would like to sound as if it is happening in the shed.</p>
</div><ol class="steps">
<li><b>Install it.</b> Open the installer and restart your music software. It comes as an Audio Unit, VST3 and CLAP, for macOS 12 or later.</li>
<li><b>Put it on a track.</b> You will find it under AMFAS. It is an effect, so give it something to chew: a voice, a snare, a whole drum loop.</li>
<li><b>Drag a hose.</b> Right for more, left for less. That is most of what there is to know.</li>
<li><b>Click the clover.</b> If you would rather not know anything at all.</li>
</ol></div>{img("window", "The Garden Hose window", "wide")}''', "welcome")

marks = [(36,372,"Speaker"),(330,322,"Hole"),(506,268,"Clothes peg"),(690,398,"Hose"),(866,330,"Sock"),(918,404,"Microphone")]
page("How it works", "Anatomy of a hose, from left to right", f'''
<div class="anat">{img("anatomy")}
{"".join(f'<b class="dot" style="left:{x}%;top:{y}%">{i+1}</b>' for i,(x,y) in enumerate([(10.5,24),(29.5,88),(51.8,9),(41,88),(90.6,91),(95.6,38)]))}</div>
<div class="grid g3 facts">
{card("", "<b class='dot'>1</b> Speaker and funnel", "What you play goes in here. A good speaker is clean. A birthday card is not.")}
{card("", "<b class='dot'>2</b> Hole", "Lets some sound out early, so you hear extra echoes before the main one.")}
{card("", "<b class='dot'>3</b> Clothes peg", "Pinches the hose. Sound bounces off the pinch both ways, and hisses as it squeezes through.")}
{card("", "<b class='dot'>4</b> Hose", "About a foot for every millisecond. The walls soak up the highs, so longer and thinner is duller.")}
{card("", "<b class='dot'>5</b> Sock", "Stuffed in the end, it stops sound echoing back up the hose. Take it out and the hose rings.")}
{card("", "<b class='dot'>6</b> Microphone", "Hears what is left. Fourteen to choose from, one of which is a tin of beans.")}
</div><div class="sum"><h2>The sum</h2><p><b>25 feet</b> of hose</p><i>&divide;</i><p><b>1,126 feet</b> a second</p><i>=</i><p><b>22 thousandths</b> of a second late</p></div>''')

spots = [(478,64),(838,12),(858,56),(858,112),(1072,60),(12,240),(1064,252),(974,340),(104,420),(912,410),(5,466),(16,498),(8,548),(8,652),(626,520),(982,622)]
legend = [("The sign","delay, length or note"),("Presets","and SAVE"),("The drip","you changed something"),("The sun","drag for temperature"),("Clouds","click for weather"),("Arrows","swap the hoses"),("Lucky clover","random hoses"),("The boot","squash it all"),("Speakers","click to change"),("Microphones","click or drag"),("What is taped to what","and how it is plumbed"),("Hose A, Hose B","which one you are adjusting"),("Nine hoses","click one"),("This hose","length to holes"),("Everything else","for both hoses"),("Stand on it","or right-click")]
page("The whole garden", "Everything on it does something", f'''<div class="map"><div class="shot">{img("window")}
{"".join(f'<b class="dot" style="left:{x/10.8:.2f}%;top:{y/7.16:.2f}%">{i+1}</b>' for i,(x,y) in enumerate(spots))}</div>
<ul>{"".join(f"<li><b class='dot'>{i+1}</b><span><b>{a}</b><br>{b}</span></li>" for i,(a,b) in enumerate(legend))}</ul></div>
<p class="foot">Hold the mouse over anything and it will tell you what it does.</p>''')

extra = ["The all-rounder. Start here.", "The clean one. For doubling voices.", "Hollow and tuned. Lovely on drums.", "Bounces like a diving board.", "Turns every click into a little laser.", "Thumps. Everything above the bass stays inside.", "Tiny and nasal. Instant telephone.", "Take the sock out and stand well back.", "Big, dark and full of echoes."]
page("Nine kinds of hose", "Click one in the rack. Hose A and hose B can be different", '<div class="grid g3 coils">' + "".join(card(img(f"coil{i}"), hoses[i], f"<em>{blurbs[i]}</em><br>{extra[i]}") for i in range(9)) + "</div>")

page("Messing about with it", "Most of this happens in the garden, not on the knobs", f'''<div class="grid g3 mess">
{card(img("long", "", "whole"), "Length", "Drag a hose, or the microphone, right for more. Hold Shift for fine moves. From one foot to a mile, or ten seconds. Click <b>ft/m</b> to change units, or type <b>25 ft</b> or <b>7.6 m</b>.")}
{card(img("holes"), "Holes", "Click a hose to poke one, up to eight. Drag it along to move that echo. Double-click it, or pull it right off, to patch it.")}
{card(img("kink"), "Kink", "Drag the peg along the hose to move the pinch, and down to pinch harder. Double-click to take it off.")}
{card(img("nosock") + img("sock"), "Sock", "Take it out (0%) for ringing pipes. Stuff it in (100%) for a clean, single echo, like the 1971 box.", "pair")}
{card(img("thin") + img("fat"), "Fatness", "Thin hoses lose their highs to the walls. Fat ones let the highs rattle from side to side.", "pair")}
{card(img("stomp"), "The boot", "Hold it down to stand on both hoses. <b>Right-click</b> it to have it stomp in time, from every half note to every sixteenth.")}
</div>''')

ms = [22.2, 7.6, 57, 177, 16, 28, 69, 206, 127, 48, 2.0, 22.2]
say = ["Traditional. Nobody ever complained about air.", "Three times the speed, a third of the delay.", "Slow and dark. Do not breathe the echo.", "Depends on the walls. Crawls in vinyl, flies in copper.", "Hissy, bright and in a hurry.", "Wobbles in pitch and volume. Cannot keep a straight face.", "Bubbles, crackle, and a surprisingly long wait.", "Dark, slow and swaying. Give it a minute.", "Wibbles.", "Gritty. It gets into everything.", "Almost instant, and glassy. Use a longer hose.", "Buzzing. Do not take the sock out."]
page("What is it filled with?", "The filling sets the speed of sound, so it sets the delay as well as the tone", '<div class="grid g4 fills">' + "".join(card(img(f"fill{i}"), f"{fillings[i]}<span>{ms[i]:g} ms</span>", say[i]) for i in range(12)) + '</div><p class="foot">Times are for 25 feet of the green garden hose at 20&deg;C. Water and honey take a different time in every hose.</p>')

page("Things to tape to the ends", "Click a speaker or microphone in the garden to change it", '<h2 class="band">Speakers</h2><div class="grid g7 bits">' + "".join(card(img(f"speaker{i}"), speakers[i], "") for i in range(14)) + '</div><h2 class="band">Microphones</h2><div class="grid g7 bits mics">' + "".join(card(img(f"mic{i}"), mics[i], "") for i in range(14)) + "</div>")

def plumb(kind):
    A = lambda x, y, w=54: f'<rect x="{x}" y="{y}" width="{w}" height="13" rx="6.5" fill="#3f9a4d" stroke="#1f2d22" stroke-width="2.4"/><text x="{x+w/2}" y="{y+10}" class="ab">A</text>'
    B = lambda x, y, w=54: f'<rect x="{x}" y="{y}" width="{w}" height="13" rx="6.5" fill="#b4603c" stroke="#1f2d22" stroke-width="2.4"/><text x="{x+w/2}" y="{y+10}" class="ab">B</text>'
    ear = lambda x, y, t: f'<circle cx="{x}" cy="{y}" r="11" fill="#eaae34" stroke="#1f2d22" stroke-width="2.4"/><text x="{x}" y="{y+4}" class="ear">{t}</text>'
    line = lambda d, dash="": f'<path d="{d}" fill="none" stroke="#1f2d22" stroke-width="2.4" {dash}/>'
    src = '<path d="M4 34 L20 34 L30 24 L30 56 L20 46 L4 46 Z" fill="#d8472b" stroke="#1f2d22" stroke-width="2.4"/>'
    inner = {0: line("M30 40H60M114 40H146") + A(60, 33.5) + ear(158, 40, "LR"),
             1: line("M30 40L60 20M30 40L60 60M114 20H146M114 60H146") + A(60, 13.5) + B(60, 53.5) + ear(158, 20, "L") + ear(158, 60, "R"),
             2: line("M30 40H40M130 40H146") + line("M82 46C90 72 130 72 150 50", 'stroke-dasharray="4 4"') + A(40, 33.5, 44) + B(86, 33.5, 44) + ear(158, 40, "LR"),
             3: line("M30 40L60 40M30 40L60 14M30 40L60 66M114 40H146M114 14H146M114 66H146") + B(60, 7.5) + A(60, 33.5) + B(60, 59.5) + ear(158, 14, "L") + ear(158, 40, "M") + ear(158, 66, "R"),
             4: line("M30 40L56 26M30 40L76 60M110 26H146M112 60L146 46") + A(56, 19.5) + '<g opacity=".62">' + B(76, 54, 36) + "</g>" + ear(158, 36, "LR")}[kind]
    return f'<svg viewBox="0 0 176 80">{src}{inner}</svg>'
page("Two hoses are better", "Plumbing, splitting and swapping", f'''<div class="grid g5 plumb">
{card(plumb(0), "One hose", "Just the front one, in the middle.")}{card(plumb(1), "Side by side", "One in each ear. Two slightly different lengths make a wide double.")}{card(plumb(2), "End to end", "A pours into B. The join leaks, so you hear A early, until you TIDY UP.")}{card(plumb(3), "Middle and sides", "One in the middle, the other spread out around it.")}{card(plumb(4), "Both at once", "The front one up close, the back one further off.")}</div>
<div class="grid g2 big">{card(img("split"), "Split A / B", "Normally both hoses share a speaker, a microphone and a filling. Press <b>SPLIT A / B</b> and each has its own: bees in one, honey in the other. The menus then follow the <b>HOSE A</b> and <b>HOSE B</b> tabs.")}
{card(img("arrows"), "Swap", "Click the arrows between the hoses to change them round. End to end, the other one goes first. Side by side, they change ears. Both at once, the far one comes close.", "tall")}</div>''')

def keys():
    out = ""; whites = "CDEFGAB"
    for i in range(14): out += f'<rect x="{4+i*22}" y="4" width="22" height="74" rx="2" fill="#f4e6c3" stroke="#1f2d22" stroke-width="2.2"/>'
    for i in range(14):
        if whites[i % 7] in "CDFGA": out += f'<rect x="{4+i*22+15}" y="4" width="14" height="45" rx="2" fill="#1f2d22"/>'
    for i, n in ((1, "D"), (5, "A")): out += f'<circle cx="{4+i*22+11}" cy="64" r="8.5" fill="#d8472b" stroke="#1f2d22" stroke-width="2"/><text x="{4+i*22+11}" y="67.6" class="ab">{n}</text>'
    return f'<svg viewBox="0 0 316 82">{out}</svg>'
page("Cut to measure", "CUT TO does the sums, so you do not need a tape measure", f'''<div class="grid g2 cut">
<div class="panel"><h2>To the beat</h2><p class="lead">Hose A is cut so that its echo lands on the beat, whatever it is made of and whatever is in it. Hose B stays in proportion.</p>
<div class="chips">{"".join(f"<b>{x}</b>" for x in ["1/64","1/32","1/16 triplet","1/16","1/8 triplet","1/8","1/8 dotted","1/4","1/4 dotted","1/2","1 bar"])}</div>
<p>It follows your song&rsquo;s tempo. Turn up ROUND AGAIN and you have a tape echo made of vinyl.</p><h3>How much hose is that?</h3><p>At 120 beats a minute, in air at 20&deg;C, a sixteenth is 141 feet. An eighth is 282 feet. A quarter is 563 feet, which is longer than most gardens.</p><p class="tip"><b>By hand</b> gives you the length back, exactly as you left it.</p></div>
<div class="panel"><h2>To a note</h2><p class="lead">Any note from C1 to B5. The hose is cut to ring at that pitch. Play a drum loop into it and the drums sing.</p>{keys()}
<ul><li><b>SOCK</b> sets how long it rings, from up to three seconds down to nothing.</li><li>Hose B&rsquo;s <b>LENGTH</b> picks what it plays against A: the same note, a fourth, a fifth or an octave.</li><li>The sign shows both. Here A is on A3, with B a fifth below on D3.</li></ul>{img("tuned", "", "sign")}</div></div>''')

page("The garden", "The microphone is outside. GARDEN sets how much of outside you hear", f'''<div class="grid g4w weather">
{card(img("weather-fine"), "Fine day", "Birds and a breeze. The hoses bounce off the shed on the left and the fence on the right.")}
{card(img("weather-rain"), "Rain", "Drops land on the hoses and play them. Cut them to a note first and they plink in tune, with nothing going in.")}
{card(img("weather-storm"), "Storm", "The wind blows the echoes about. Thunder, sometimes, just after the flash.")}
{card(img("weather-night"), "Still night", "Longer, softer echoes. Crickets, which chirp faster when it is warm, and an owl.")}</div>
<div class="grid g3 sunrow">{card(img("sun"), "The sun", "Drag it up to warm the air. Sound is quicker in warm air, so the delay gets shorter. Double-click for a normal day.", "side")}
{card(img("sunhot"), "Too much sun", "50&deg;C is as hot as it gets. Down at the other end, below freezing, it snows.", "side")}
<div class="card note"><div class="txt"><h3>Changing the weather</h3><p>Click any cloud. If GARDEN is at zero, it opens the door a little so that you can hear it.</p></div></div></div>''')

knobs = [("TAP","How hard the speaker is pushed. Warm, then broken."),("ROUND AGAIN","Sends the end back to the start. Fades below 100%. Above it, the hose plays itself."),("WIGGLE","Somebody is waving the hose about. Chorus, then seasickness."),("HOW FAST","How quickly they are waving it."),("TIDY UP","From duct tape and a funnel to a careful engineer. Flatter and brighter."),("GARDEN","How much of outside you hear."),("WIDTH","How far apart the hoses are. 0% is mono."),("MIX","At 50%, dry and hose are both at full level, which is what you want for doubling."),("LEVEL","How loud it all is."),("STAND ON IT","Hold to squash both hoses. Right-click to have it done in time.")]
page("The taps", "The controls on the right work on both hoses at once", f'''<div class="grid g2 taps">{"".join(f'<div class="tap"><svg viewBox="-40 -40 80 80"><path d="{"M"+" L".join("%.1f %.1f" % (0,0) for _ in range(1))}" /><circle r="36" fill="none" stroke="#2c4434" stroke-width="5"/>{flower}<circle r="8" fill="#eaae34" stroke="#1f2d22" stroke-width="2.4"/></svg><div><h3>{a}</h3><p>{b}</p></div></div>' for (a,b), flower in zip(knobs, ['<path d="' + "M" + " ".join(("" if k == 0 else "L") + f"{(25+4.5*math.cos(5*(2*math.pi*k/90)))*math.sin(2*math.pi*k/90+j*.5):.1f} {-(25+4.5*math.cos(5*(2*math.pi*k/90)))*math.cos(2*math.pi*k/90+j*.5):.1f}" for k in range(90)) + 'Z" fill="#d8472b" stroke="#1f2d22" stroke-width="2.6"/>' + f'<path d="M{11*math.sin(j*.5):.1f} {-11*math.cos(j*.5):.1f}L{23*math.sin(j*.5):.1f} {-23*math.cos(j*.5):.1f}" stroke="#f4e6c3" stroke-width="4"/>' for j in range(10)]))}</div>
<p class="foot">Double-click a tap to put it back where it started.</p>''')

page("Presets, drips and luck", "How to find a good hose, and how to find it again", f'''<div class="grid g3 pres">
{card(img("drip"), "The drip", "Change a preset and it springs a leak. Click the drip, or pick the preset again, to put it back as it was. No drip means nothing has changed.")}
{card(img("clover"), "The four-leaf clover", "Click it for two hoses nobody has thought of. It listens first, so it avoids the silent ones. <b>Right-click</b> to go back, up to 30 times.", "tall")}
<div class="card note"><div class="txt"><h3>What luck leaves alone</h3><p>MIX, LEVEL, WIDTH, CUT TO, GARDEN, the weather and the boot stay as you set them. So cut to a note, then keep clicking.</p><h3>Saving your own</h3><p>Press SAVE and give it a name. Yours go at the top of the menu, which can also delete them.</p><p>Each one is a small file in your home folder, in <b>Library / Audio / Presets / AMFAS / Garden Hose</b>. Copy them to share them.</p></div></div></div><h2 class="band names">{len(presets)} to start with</h2><div class="chips all">{"".join(f"<b>{x}</b>" for x in presets)}</div>''')

rec = [("The 1971 box","For voices",["Lab Tubing, 15.8 and 18.1 ft, Mic Capsule at each end","SOCK 95%, TIDY UP 90%","Side by side, MIX 50%"],"The 1971 Box"),
("Drums in a pipe","For drum loops",["Copper Pipe in both hoses","CUT TO the root note of your song","SOCK 15%, Good Speaker, Good Mic"],"Copper in D"),
("Stomp box","For pads and long chords",["Guitar Stack into Fire Hose","Right-click the boot, choose 1/8","MIX 80%"],"Left, Right, Left"),
("Rain harp","For silence",["Copper and PVC, CUT TO A3, no socks","Click a cloud, choose Rain","GARDEN 75%, and play nothing at all"],"Rain on the Pipes"),
("Dub in the shed","For snares and offbeats",["Pool Hose in A, Garden Hose in B, CUT TO 1/8","ROUND AGAIN 72%, SOCK 60%","WIGGLE 22%, TAP 6 dB"],"Dub in the Shed"),
("Bees and honey","For regret",["SPLIT A / B: bees in A, honey in B","End to end, TIDY UP 5%","Then click the arrows"],"Bees and Honey")]
page("Six things to try", "Each of these is also a preset, if you are in a hurry", '<div class="grid g3 rec">' + "".join(f'<div class="card r{i}"><div class="txt"><h3>{a}</h3><em>{b}</em><ul>{"".join(f"<li>{x}</li>" for x in c)}</ul><p class="pre">Preset: <b>{d}</b></p></div></div>' for i,(a,b,c,d) in enumerate(rec)) + "</div>")

pages.append(f'''<section class="page back"><div class="stars">{"".join(f'<i style="left:{(i*163.7)%1123:.0f}px;top:{(i*71.3+9)%330:.0f}px;width:{4 if i%5==0 else 2.5}px"></i>' for i in range(110) if (i*163.7)%1123 > 800 or (i*71.3+9)%330 < 62)}</div><div class="moon"></div>
<div class="backtext"><h1>Where it came from</h1><p>Duane H. Cooper and Bill Putnam put sound down a coiled plastic tube and sold the box as the Cooper Time Cube. Sylvia Massy does it with a small amp, a funnel, an old lavalier microphone and 25 feet of hose from the hardware store. The first preset, <b>Hardware Store Trip</b>, is that.</p>
<p>The delays, losses and echoes start from real physics and are then exaggerated until you can hear them. The bees are not from real physics.</p>
<div class="small"><p><b>Source, new versions and problems:</b> github.com/clickysteve/garden-hose</p><p>By AMFAS, allmyfriendsaresynths.com. Free software under the GNU AGPLv3, built with JUCE. Not connected with Universal Audio, or with Sylvia Massy, or with any bees.</p></div></div>{hedge(1123, "#3a5c3a")}<div class="lawn night"></div><p class="end">Please coil neatly after use.</p></section>''')

css = '''
@page{size:1123px 794px;margin:0}*{box-sizing:border-box;margin:0;padding:0}
:root{--ink:#1f2d22;--cream:#f4e6c3;--sky:#bfdccf;--red:#d8472b;--must:#eaae34;--shed:#2c4434;--lawn:#86ad55}
body{font-family:Futura,"Jost","Century Gothic",sans-serif;color:var(--ink);-webkit-print-color-adjust:exact;print-color-adjust:exact;font-size:14.5px;line-height:1.38}
.page{width:1123px;height:794px;position:relative;overflow:hidden;background:var(--cream);break-after:page}.page:last-child{break-after:auto}
h1,h2,h3{font-weight:700;line-height:1.1}em{color:#a8371f;font-style:normal}img,svg{display:block}
header{height:128px;background:var(--sky);position:relative}header h1{position:absolute;left:44px;top:20px;font-size:40px;z-index:2}header p{position:absolute;left:46px;top:67px;font-size:16px;z-index:2}
.hedge{position:absolute;left:0;bottom:-2px;width:1123px;height:44px}header::after{content:"";position:absolute;left:0;right:0;bottom:-3px;height:3px;background:var(--ink)}
.num{position:absolute;right:40px;top:20px;width:42px;height:42px;border-radius:50%;background:var(--red);color:var(--cream);border:3px solid var(--ink);display:grid;place-items:center;font-size:17px;z-index:2}
.cl{position:absolute;height:17px;width:86px;border-radius:9px;background:var(--cream)}.cl::before{content:"";position:absolute;left:20px;bottom:4px;width:44px;height:22px;border-radius:11px;background:var(--cream)}
.c1{right:240px;top:50px}.c2{right:128px;top:32px;transform:scale(.7)}
main{padding:24px 40px 0;height:663px;position:relative}
.grid{display:grid;gap:16px}.g2{grid-template-columns:1fr 1fr}.g3{grid-template-columns:repeat(3,1fr)}.g4{grid-template-columns:repeat(4,1fr)}.g5{grid-template-columns:repeat(5,1fr)}.g7{grid-template-columns:repeat(7,1fr)}.g4w{grid-template-columns:repeat(4,1fr)}
.card{border:2.6px solid var(--ink);border-radius:9px;background:#fffaf0;overflow:hidden;display:flex;flex-direction:column}.card .txt{padding:11px 14px 12px}.card h3{font-size:18px;margin-bottom:4px}.pic{overflow:hidden;border-bottom:2.6px solid var(--ink)}.pic:empty{display:none}.pic img{width:100%;height:100%;object-fit:cover}
.dot{display:inline-grid;place-items:center;width:25px;height:25px;border-radius:50%;background:var(--red);color:var(--cream);border:2.4px solid var(--ink);font-size:12.5px;font-weight:700;line-height:1;vertical-align:2px;margin-right:4px}
.foot{position:absolute;left:40px;right:40px;bottom:20px;text-align:center;color:#a8371f;font-size:15px}
.lead{font-size:19px;line-height:1.36;margin-bottom:12px}
.cover,.back{background:var(--sky)}.cover .logo{position:absolute;left:84px;top:86px;width:760px}.cover h2{position:absolute;left:102px;top:218px;font-size:46px}.tag{position:absolute;left:104px;top:280px;font-size:23px}.ver{position:absolute;left:104px;top:316px;font-size:16px;color:#a8371f}
.cover .lawn{position:absolute;left:0;right:0;bottom:0;height:264px;overflow:hidden;border-top:3px solid var(--ink)}.cover .lawn img{width:1123px}.cover .hedge{bottom:260px;height:82px}
.k1{left:560px;top:330px;transform:scale(1.5)}.k2{left:780px;top:250px;transform:scale(1.1)}
.sun{position:absolute;left:930px;top:120px;width:0;height:0}.sun b{position:absolute;left:-52px;top:-52px;width:104px;height:104px;border-radius:50%;background:#e9a02f;border:3.4px solid var(--ink)}.sun b::before{content:"";position:absolute;left:28px;top:34px;width:8px;height:11px;border-radius:50%;background:var(--ink);box-shadow:32px 0 var(--ink)}.sun b::after{content:"";position:absolute;left:35px;top:50px;width:28px;height:14px;border:3.4px solid var(--ink);border-top:0;border-radius:0 0 16px 16px}
.sun i{position:absolute;width:8px;height:19px;left:-4px;top:-9px;background:#e9a02f}''' + "".join(f".sun i:nth-child({i+1}){{transform:rotate({i*30}deg) translateY(-74px)}}" for i in range(12)) + '''
.two{display:grid;grid-template-columns:1fr 1.08fr;gap:34px}.two p{margin-bottom:10px}.steps{list-style:none;counter-reset:s;display:grid;gap:9px}.steps li{counter-increment:s;position:relative;min-height:52px;padding:9px 14px 9px 54px;background:#fffaf0;border:2.6px solid var(--ink);border-radius:9px}.steps li::before{content:counter(s);position:absolute;left:12px;top:10px;width:28px;height:28px;border-radius:50%;background:var(--must);border:2.4px solid var(--ink);display:grid;place-items:center;font-weight:700}
.welcome .wide{position:absolute;left:40px;top:318px;width:1043px;border:3px solid var(--ink);border-radius:9px 9px 0 0}
.anat{position:relative;border:3px solid var(--ink);border-radius:9px;margin:14px 0 24px}.anat img{width:100%;border-radius:6px}.anat .dot,.shot .dot{position:absolute;margin:0;transform:translate(-50%,-50%);width:30px;height:30px;font-size:15px}
.whole{object-fit:contain!important}.card:has(.whole) .pic{background:var(--sky)}.sum{display:flex;align-items:center;justify-content:space-between;background:var(--must);border:2.6px solid var(--ink);border-radius:9px;padding:14px 24px;margin-top:16px;font-size:18px}.sum i{font-style:normal;font-size:30px;font-weight:700}.sum b{font-size:22px}.facts .card{min-height:112px}.facts .txt p{font-size:15.5px}
.map{display:grid;grid-template-columns:800px 1fr;gap:18px}.shot{position:relative;border:3px solid var(--ink);border-radius:6px;align-self:start}.shot img{width:100%;border-radius:3px}.shot .dot{width:23px;height:23px;font-size:11.5px}.map ul{list-style:none;display:grid;gap:4.5px;font-size:12.6px;line-height:1.2}.map li{display:flex;gap:5px;align-items:center}
.coils .card{flex-direction:row;align-items:center;height:190px}.coils .pic{border:0;border-right:2.6px solid var(--ink);background:var(--sky);width:142px;height:100%;flex:none;display:grid;place-items:center}.coils .pic img{width:118px;height:auto}.coils h3{font-size:21px}
.mess .card{height:300px}.mess .pic{height:158px}.pair .pic{display:grid;grid-template-columns:1fr 1fr}.pair .pic img+img{border-left:2.6px solid var(--ink)}
.fills{gap:12px}.fills .card{height:189px}.fills .pic{height:98px;flex:none}.fills h3{font-size:16.5px}.fills h3 span{float:right;color:#a8371f;font-size:14.5px}.fills p{font-size:13.6px;line-height:1.25}.fills .txt{padding:9px 12px}
.band{font-size:19px;margin:0 0 7px}.bits{gap:8px;margin-bottom:9px}.bits .card{height:134px}.bits .pic{height:100px;flex:none}.bits .txt{padding:0 4px;display:grid;place-items:center;flex:1;text-align:center}.bits h3{font-size:12px;margin:0}.bits p{display:none}main:has(.bits){padding-top:12px}.bits h3{line-height:1.05}
.plumb .card{height:246px}.plumb .pic{background:var(--sky);padding:14px 10px;height:112px;flex:none;display:grid;place-items:center}.plumb svg{width:100%}.ab,.ear{font:700 9.5px Futura;fill:#f4e6c3;text-anchor:middle}.ear{fill:#1f2d22;font-size:9.5px}
.big{margin-top:18px}.big .card{height:340px}.big .pic{height:170px;flex:none;background:var(--shed)}.big .pic img{object-fit:contain}.big p{font-size:17px}.big .tall .pic{background:#789f4b}
.panel{border:2.6px solid var(--ink);border-radius:9px;background:#fffaf0;padding:20px 24px;height:590px}.panel h2{font-size:27px;margin-bottom:10px}.panel p{margin-bottom:12px}.chips{display:flex;flex-wrap:wrap;gap:9px;margin:20px 0}.chips b{border:2.4px solid var(--ink);border-radius:20px;padding:8px 15px;background:var(--must);font-size:16px}.panel ul{margin:14px 0 14px 18px;display:grid;gap:5px;font-size:15px}.panel svg{width:100%;margin-top:4px}.tip{background:var(--sky);border:2.4px solid var(--ink);border-radius:9px;padding:12px 16px}.sign{width:300px;margin:0 auto}
.weather{grid-template-columns:1fr 1fr!important;gap:14px}.weather .card{flex-direction:row;height:204px}.weather .pic{width:318px;flex:none;border:0;border-right:2.6px solid var(--ink)}.weather .txt{padding:12px}.weather p{font-size:13.8px}.sunrow{margin-top:14px}.side{flex-direction:row;height:178px}.side .pic{width:140px;flex:none;border:0;border-right:2.6px solid var(--ink)}.note{background:var(--must)}.sunrow .note{height:178px}.note p{margin-bottom:8px}
.taps{gap:13px 30px}.tap{display:flex;gap:16px;align-items:center;height:100px;background:var(--shed);color:var(--cream);border:2.6px solid var(--ink);border-radius:9px;padding:0 18px}.tap svg{width:76px;flex:none}.tap h3{color:var(--must);font-size:19px;margin-bottom:3px}.tap p{font-size:15px;line-height:1.3}
.pres .card{height:384px}.pres .pic{height:176px;flex:none;background:var(--sky)}.pres .card:first-child .pic img{object-fit:contain}.pres h3{font-size:20px;margin:3px 0 5px}.pres p{font-size:15.5px}.pres .note p{margin-bottom:9px;font-size:14.8px}.pres .tall .pic{background:#789f4b}.pres .tall img{object-fit:contain}.names{margin:16px 0 9px}.all{gap:6px;margin:0}.all b{font-size:12.6px;padding:4px 10px;background:#fffaf0;border-width:2px}
.rec .card{height:290px;color:var(--ink)}.rec h3{font-size:24px;margin-bottom:2px}.rec em{font-size:15px;color:inherit;opacity:.75}.rec .txt{padding:18px 20px;height:100%;position:relative}.rec ul{margin:14px 0 0 18px;display:grid;gap:7px;font-size:16px}.pre{position:absolute;left:20px;bottom:16px;font-size:15px}
.r0{background:#bfdccf}.r1{background:#e79a6b}.r2{background:#eaae34}.r3{background:#9cc7dd}.r4{background:#a9c77c}.r5{background:#f3c56a}
.back{background:#1d2b4a;color:var(--cream)}.stars i{position:absolute;height:auto;aspect-ratio:1;border-radius:50%;background:var(--cream);opacity:.8}.moon{position:absolute;right:120px;top:80px;width:110px;height:110px;border-radius:50%;background:var(--cream);border:3.4px solid var(--ink)}.moon::before{content:"";position:absolute;left:28px;top:44px;width:15px;height:3.4px;background:var(--ink);box-shadow:32px 0 var(--ink)}.moon::after{content:"";position:absolute;left:42px;top:58px;width:20px;height:9px;border:3.4px solid var(--ink);border-top:0;border-radius:0 0 12px 12px}
.backtext{position:absolute;left:84px;top:84px;width:680px;font-size:18px;z-index:2}.backtext h1{font-size:44px;margin-bottom:18px}.backtext p{margin-bottom:14px}.small{font-size:14.5px;margin-top:22px;opacity:.9}.back .hedge{bottom:168px;height:84px}.lawn.night{position:absolute;left:0;right:0;bottom:0;height:170px;border-top:3px solid var(--ink);background:repeating-linear-gradient(100deg,#40593f 0 62px,#4a6646 62px 124px)}.end{position:absolute;left:0;right:0;bottom:66px;text-align:center;font-size:25px;font-weight:700}
'''
if __name__ == "__main__":
    draw()
    html = work / "manual.html"
    html.write_text(f'<!DOCTYPE html><html lang="en"><meta charset="utf-8"><title>Garden Hose: The Owner\'s Manual</title><style>{css}</style><body>{"".join(pages)}</body></html>')
    chrome = os.environ.get("CHROME", "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome")
    pdf = root / "docs/Garden-Hose-Manual.pdf"
    subprocess.run([chrome, "--headless", "--disable-gpu", f"--user-data-dir={work/'chrome'}", "--no-pdf-header-footer", f"--print-to-pdf={pdf}", html.as_uri()], check=True, stderr=subprocess.DEVNULL, timeout=120)
    images = root / "docs/images"; images.mkdir(exist_ok=True)
    for n in ["window", "window-rain", "window-night"]: shutil.copyfile(art / f"{n}.png", images / f"{n}.png")
    print(f"{len(pages)} pages, {pdf.stat().st_size / 1e6:.1f} MB")
