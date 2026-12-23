{
const $ = s => document.querySelector(s), all = s => [...document.querySelectorAll(s)], FT = 3.280839895;
const press = (list, on) => list.forEach(b => b.setAttribute('aria-pressed', on(b)));
const S = { hose: 0, fill: 0, feet: 25, temp: 20, metres: false, beat: 5, note: 50, spot: 0 };

// ---------- the same sums as Source/HoseEngine.h and Source/PluginProcessor.cpp ----------
const speed = (t, f, c) => { const [gas, fixed, liquid, push] = G.fills[f].v, h = G.hoses[t];
  return fixed > 0 ? fixed : liquid > 0 ? liquid / Math.sqrt(1 + push * h.wall / h.stiff) : gas * Math.sqrt(Math.max(.1, 1 + c / 273.15)); };
const seconds = () => Math.min(10, S.feet / FT / speed(S.hose, S.fill, S.temp));
const number = v => v < 20 ? v.toFixed(1) : Math.round(v).toLocaleString('en-GB');
const long = feet => S.metres ? number(feet / FT) + ' m' : number(feet) + ' ft';
const late = s => s >= 1 ? s.toFixed(2) + ' seconds' : (s * 1000 < 20 ? (s * 1000).toFixed(1) : Math.round(s * 1000)) + ' ms';
const beats = [['1/64', 1/16], ['1/32', 1/8], ['1/16 triplet', 1/6], ['1/16', 1/4], ['1/8 triplet', 1/3], ['1/8', 1/2], ['1/8 dotted', 3/4], ['1/4', 1], ['1/4 dotted', 1.5], ['1/2', 2], ['1 bar', 4]];
const names = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
const noteName = m => names[m % 12] + (Math.floor(m / 12) - 1), hz = m => 440 * 2 ** ((m - 69) / 12);

// ---------- the hose on the lawn ----------
const pipe = $('#pipe'), still = matchMedia('(prefers-reduced-motion: reduce)');
pipe.innerHTML = `<g fill="none" stroke-linecap="round" stroke-linejoin="round"><path id="p1" stroke="#1f2d22"/><path id="p2"/><path id="p3" stroke="#fff" stroke-opacity=".28"/></g>
<g stroke="#1f2d22" stroke-width="4" stroke-linejoin="round"><path d="M96 82 L128 102 L128 132 L96 152Z" fill="#a9b0ad"/><rect x="18" y="70" width="80" height="94" rx="8" fill="#cf9b5e"/><circle cx="58" cy="117" r="29" fill="#2c4434"/><circle cx="58" cy="117" r="10" fill="#eaae34"/></g>
<g stroke="#1f2d22" stroke-width="4"><path d="M700 146 V214 M674 214 H726" fill="none"/><rect x="654" y="104" width="54" height="26" rx="6" fill="#a9b0ad"/><circle cx="716" cy="117" r="22" fill="#f4e6c3"/></g><circle id="blob" r="9" fill="#f4e6c3" stroke="#1f2d22" stroke-width="4"/>`;
const paths = ['#p1', '#p2', '#p3'].map($), blob = $('#blob');
let total = 1, began = 0, seen = true;
const lay = () => {   // more loops for more hose
  const loops = S.feet < 5 ? 0 : Math.min(9, Math.max(2, Math.round(2 + Math.log2(S.feet / 6)))), x0 = 128, wide = 528, r = Math.min(36, 120 / Math.max(1, loops) + 14), steps = 40 * (loops + 1); let d = '';
  for (let i = 0; i <= steps; i++) { const u = i / steps, a = 2 * Math.PI * loops * u; d += `${i ? 'L' : 'M'}${(x0 + wide * u + Math.max(r * 1.15, 1.7 * wide / (2 * Math.PI * Math.max(1, loops))) * Math.sin(a) * !!loops).toFixed(1)} ${(117 + (loops ? 0 : 26 * Math.sin(Math.PI * u)) + 26 * Math.sin(Math.PI * u) ** .5 * !!loops - r * (1 - Math.cos(a))).toFixed(1)}`; }
  const w = 9 + 1.7 * Math.sqrt(G.hoses[S.hose].bore);
  paths.forEach((p, i) => { p.setAttribute('d', d); p.setAttribute('stroke-width', [w + 8, w, w * .28][i]); }); paths[1].setAttribute('stroke', G.hoses[S.hose].c);
  total = paths[1].getTotalLength(); };
const run = now => { const s = seconds(), slow = Math.max(s, Math.min(s * 20, 3)), at = ((now - began) / 1000) % (slow + .7);
  const p = paths[1].getPointAtLength(total * Math.min(1, at / slow)); blob.setAttribute('cx', p.x); blob.setAttribute('cy', p.y); blob.style.opacity = at > slow ? 0 : 1;
  if (seen && !still.matches) requestAnimationFrame(run); };
new IntersectionObserver(([e]) => { const was = seen; seen = e.isIntersecting; if (seen && !was) requestAnimationFrame(run); }).observe(pipe);

const show = () => {
  const h = G.hoses[S.hose], f = G.fills[S.fill], s = seconds(), c = speed(S.hose, S.fill, S.temp), fps = Math.round(S.metres ? c : c * FT).toLocaleString('en-GB'), unit = S.metres ? 'metres' : 'feet';
  $('#late').textContent = late(s); $('#lateof').textContent = `late, down ${long(S.feet)} of ${h.n} full of ${f.n.toLowerCase()}`;
  $('#hname').textContent = h.n; $('#hsay').textContent = h.blurb + ' ' + h.extra; $('#fsay').textContent = f.n + ': ' + f.say;
  $('#lenout').textContent = long(S.feet); $('#tempout').textContent = S.temp + '°C';
  $('#len').setAttribute('aria-valuetext', long(S.feet)); $('#temp').setAttribute('aria-valuetext', S.temp + ' degrees');
  $('#sum').innerHTML = `<p><b>${long(S.feet)}</b> of hose</p><i>÷</i><p><b>${fps} ${unit}</b> a second</p><i>=</i><p><b>${late(s)}</b> late</p>`;
  press(all('[data-hose]'), b => +b.dataset.hose === S.hose); press(all('[data-fill]'), b => +b.dataset.fill === S.fill); press(all('[data-unit]'), b => (b.dataset.unit === 'm') === S.metres);
  const b = $('#benchplay'); b.dataset.clip = `h${S.hose}f${S.fill}`; b.dataset.name = `${h.n}, ${f.n.toLowerCase()}`; mark();
  $('#cutwith').textContent = `${h.n}, full of ${f.n.toLowerCase()}, at ${S.temp}°C`;
  const bpm = Math.min(400, Math.max(20, +$('#bpm').value || 120)), full = beats[S.beat][1] * 60 / bpm, t = Math.min(10, full);
  $('#beatsay').innerHTML = `<b>${long(t * c * FT)}</b> for a delay of ${late(t)}.` + (full > 10 ? ' Ten seconds is as late as a hose gets.' : '');
  press(all('[data-beat]'), b => +b.dataset.beat === S.beat);
  $('#notesay').innerHTML = `<b>${long(c / (2 * hz(S.note)) * FT)}</b> rings at ${noteName(S.note)}, ${hz(S.note).toFixed(1)} Hz.`;
  press(all('[data-note]'), b => +b.dataset.note === S.note); };
const zoom = () => {   // a close-up of the window, centred on the spot
  const z = $('#zoom'), W = z.clientWidth, H = z.clientHeight, big = 2.7 * W, [x, y] = G.spots[S.spot], at = (p, whole, box) => -Math.min(whole - box, Math.max(0, p * whole - box / 2));
  z.style.backgroundSize = big + 'px'; z.style.backgroundPosition = `${at(x / 1080, big, W)}px ${at(y / 716, big * 716 / 1080, H)}px`; };
addEventListener('resize', zoom);
const spot = i => { S.spot = (i + 16) % 16; const [a, t] = G.legend[S.spot]; $('#tell').innerHTML = `<h3>${S.spot + 1}. ${a}</h3><p>${G.more[S.spot]}</p>`; zoom(); press(all('[data-spot]'), b => +b.dataset.spot === S.spot); };

// ---------- sound: the hose and the dry loop run together, so you can flip between them ----------
let ctx, now = null, turn = 0, isDry = false; const kept = {};
const get = k => kept[k] ||= fetch(`site/sound/${k}.mp3`).then(r => { if (!r.ok) throw r.status; return r.arrayBuffer(); }).then(a => ctx.decodeAudioData(a)).catch(e => { delete kept[k]; throw e; });
const mark = () => press(all('[data-clip]'), b => !!now && now.clip === b.dataset.clip);
const mute = () => { if (now?.wet) { const t = ctx.currentTime; now.wet.gain.setTargetAtTime(isDry ? 0 : 1, t, .01); now.dry.gain.setTargetAtTime(isDry ? 1 : 0, t, .01); } $('#dry').setAttribute('aria-pressed', isDry); };
const stop = () => { turn++; now?.nodes?.forEach(n => { n.onended = null; n.stop(); }); now = null; $('#bar').hidden = true; document.body.classList.remove('playing'); mark(); };
const start = async (clip, name) => {
  stop(); const mine = turn; ctx ||= new (window.AudioContext || window.webkitAudioContext)(); ctx.resume();
  now = { clip }; mark(); $('#barname').textContent = name; $('#track').style.transform = 'scaleX(0)'; $('#bar').hidden = false; document.body.classList.add('playing'); $('#oops').textContent = '';
  try {
    const [w, d] = await Promise.all([get(clip), get('dry')]); if (mine !== turn) return;
    const from = ctx.currentTime + .03, part = buffer => { const n = ctx.createBufferSource(), g = ctx.createGain(); n.buffer = buffer; n.connect(g).connect(ctx.destination); n.start(from); return [n, g]; };
    const [a, wet] = part(w), [c, dry] = part(d); wet.gain.value = isDry ? 0 : 1; dry.gain.value = isDry ? 1 : 0; now = { clip, wet, dry, nodes: [a, c] }; a.onended = stop;
    const tick = () => { if (mine !== turn) return; $('#track').style.transform = `scaleX(${Math.min(1, Math.max(0, (ctx.currentTime - from) / w.duration))})`; requestAnimationFrame(tick); }; tick();
  } catch { if (mine === turn) { stop(); $('#oops').textContent = 'That sound would not load. Try again in a moment.'; } } };

// ---------- weather ----------
const skies = [['fine', 'Fine day', 'Birds and a breeze. The hoses bounce off the shed on the left and the fence on the right.'], ['rain', 'Rain', 'Drops land on the hoses and play them. Cut them to a note first and they plink in tune, with nothing going in.'],
  ['storm', 'Storm', 'The wind blows the echoes about. Thunder, sometimes, just after the flash.'], ['night', 'Still night', 'Longer, softer echoes. Crickets, which chirp faster when it is warm, and an owl.']];
const sky = i => { const [f, n, t] = skies[i], im = $('.view img'), b = $('#skyplay'); im.src = `site/art/weather-${f}.webp`; im.alt = 'The garden: ' + n.toLowerCase(); $('#skysay').textContent = t; b.dataset.clip = 'weather' + i; b.dataset.name = n; press(all('[data-sky]'), b => +b.dataset.sky === i); mark(); };

// ---------- wiring ----------
$('#beats').innerHTML = beats.map(([n], i) => `<button data-beat="${i}">${n}</button>`).join('');
{ let x = 0; $('#keys').innerHTML = Array.from({ length: 60 }, (_, i) => { const m = 24 + i, black = names[m % 12].length > 1, left = black ? x - 12 : x; if (!black) x += 34;
  return `<button data-note="${m}" class="${black ? 'black' : ''}" style="left:${left}px" aria-label="${noteName(m).replace('#', ' sharp ')}">${m % 12 ? '' : noteName(m)}</button>`; }).join(''); }
document.addEventListener('click', e => { const b = e.target.closest('button'); if (!b) return; const d = b.dataset;
  if (d.clip) return now?.clip === d.clip ? stop() : start(d.clip, d.name);
  if (d.hose || d.fill) { if (d.hose) S.hose = +d.hose; else S.fill = +d.fill; lay(); began = performance.now(); show(); if (now && /^h\d/.test(now.clip)) start($('#benchplay').dataset.clip, $('#benchplay').dataset.name); }
  if (d.unit) { S.metres = d.unit === 'm'; show(); } if (d.beat) { S.beat = +d.beat; show(); } if (d.note) { S.note = +d.note; show(); }
  if (d.spot) spot(+d.spot); if (d.sky) { const was = now?.clip.startsWith('weather'); sky(+d.sky); if (was) start($('#skyplay').dataset.clip, $('#skyplay').dataset.name); }
  if (b.id === 'prev') spot(S.spot - 1); if (b.id === 'next') spot(S.spot + 1); if (b.id === 'stop') stop(); if (b.id === 'dry') { isDry = !isDry; mute(); } });
$('#len').addEventListener('input', e => { S.feet = 5280 ** (e.target.value / 1000); lay(); show(); });
$('#temp').addEventListener('input', e => { S.temp = +e.target.value; show(); }); $('#bpm').addEventListener('input', show);
const parts = all('main section'), tabs = all('nav a'), box = $('nav div'); let here = null;
const scrolled = () => { const h = document.documentElement; $('#flow').style.transform = `scaleX(${h.scrollTop / Math.max(1, h.scrollHeight - innerHeight)})`;
  const at = parts.filter(p => p.getBoundingClientRect().top < innerHeight * .4).pop()?.id; if (at === here) return; here = at;
  tabs.forEach(a => { const on = a.hash === '#' + at; a.classList.toggle('on', on); if (on) { a.setAttribute('aria-current', 'true'); box.scrollTo({ left: a.offsetLeft - box.clientWidth / 2 + 40 }); } else a.removeAttribute('aria-current'); }); };
addEventListener('scroll', scrolled, { passive: true });
$('#len').value = Math.round(1000 * Math.log(25) / Math.log(5280)); lay(); show(); spot(0); sky(0); scrolled(); requestAnimationFrame(run); $('#keybox').scrollLeft = 400;
}
