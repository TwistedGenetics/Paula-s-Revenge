#!/usr/bin/env python3
# Paula's Revenge (PF-024) - the manual, from one source: docs/manual-src/chapters (Markdown) + diagrams (SVG), pictures of the real app
# (ui2_test's pw7Shots, PW7_SCALE=2, with every control's place), the command registry and the shortcut list (ui2_test's manualData), and
# README.md for the app's Reference chapters. It makes docs/manual/index.html (searchable, offline), the three PDFs' pages, and help.zip
# (what HELP reads). tools/make_docs.sh runs all of it.
#     python3 tools/make_manual.py <shots folder> <data.json> <work folder>
# A figure:  ![Caption](shot crop=x,y,w,h w=0.6)  then its numbers:  @ CONTROL'S WORDS | text   or   @ x,y | text   (the app's own 1440 x 940).
# A control that isn't on the page, a chapter that names a key or command the app doesn't have: an error, never a quiet mistake.
import sys, os, re, json, html, io, subprocess, zipfile
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); SRC = ROOT + '/docs/manual-src'; OUT = ROOT + '/docs/manual'
SHOTS, DATA, WORK = sys.argv[1], json.load(open(sys.argv[2])), sys.argv[3]
W, H = 1440, 940; errors = []; used = set()
os.makedirs(WORK + '/img', exist_ok=True)
FONT = ROOT + '/Resources/fonts/AtkinsonHyperlegible-Bold.ttf'
esc = lambda t: html.escape(t, quote=False)

# ------------------------------------------------------------------ pictures
def control(shot, words):
    f = f'{SHOTS}/{shot}_{W}x{H}.json'; nth = 1
    m = re.match(r'(.*)#(\d)$', words)
    if m: words, nth = m[1], int(m[2])
    hits = [c['r'] for c in json.load(open(f)) if c['t'].strip() == words]
    if len(hits) < nth: return None
    x, y, w, h = hits[nth - 1]; return x + w / 2, y + h / 2, w, h

def figure(shot, crop, width, marks, name):
    """the picture with its numbered marks -> (file, w, h, share of the page's width)"""
    if shot.startswith('diagram:'):
        svg = f'{SRC}/diagrams/{shot[8:]}.svg'; png = f'{WORK}/img/{name}.png'; t = open(svg).read(); vw = int(re.search(r'viewBox="0 0 (\d+) (\d+)"', t)[1]); used.add(svg)
        subprocess.run(['node', ROOT + '/tools/svg_png.js', svg, png, '1.6'], check=True)
        im = Image.open(png).convert('RGB'); width = width or min(1.0, vw / 900)
    else:
        f = f'{SHOTS}/{shot}_{W}x{H}.png'
        if not os.path.exists(f): errors.append(f'{name}: no picture {shot}'); return None
        im = Image.open(f).convert('RGB'); s = im.width / W; cx, cy, cw, ch = crop or (0, 0, W, H); width = width or 1.0
        im = im.crop((int(cx * s), int(cy * s), int((cx + cw) * s), int((cy + ch) * s)))
        target = int(min(im.width, max(900, 1560 * width))); k = target / im.width
        if k < 1: im = im.resize((target, round(im.height * k)), Image.LANCZOS)
        if marks:
            d = ImageDraw.Draw(im); per = im.width / cw          # picture pixels for one of the app's
            R = max(15, 0.0145 * im.width / max(width, 0.4)) ; font = ImageFont.truetype(FONT, int(R * 1.35)); taken = []
            for n, (at, _) in enumerate(marks, 1):
                right = at.startswith('>'); at = at.lstrip('>'); m = re.match(r'^(\d+),(\d+)$', at)   # (>: its number at the control's right)
                if m: px, py, pw, ph = int(m[1]), int(m[2]), 0, 0
                else:
                    c = control(shot, at)
                    if c is None: errors.append(f'{name} ({shot}): the control "{at}" is not on that page'); continue
                    px, py, pw, ph = c
                x, y = (px - cx) * per, (py - cy) * per
                if not (0 <= x <= im.width and 0 <= y <= im.height): errors.append(f'{name} ({shot}): mark {n} "{at}" is outside the picture')
                if pw:   # beside the control's top left corner, so its words stay readable; a thin frame says which one
                    hw, hh = pw * per / 2, ph * per / 2; d.rounded_rectangle((x - hw - 2, y - hh - 2, x + hw + 2, y + hh + 2), radius=6, outline='#ffb000', width=max(2, int(per * 1.6)))
                    x, y = (x + hw + R * 0.9, y) if right else (x - hw - R * 0.35, y - hh - R * 0.35)
                x = min(max(x, R + 2), im.width - R - 2); y = min(max(y, R + 2), im.height - R - 2)
                for tx, ty in taken:
                    if abs(tx - x) < R * 1.9 and abs(ty - y) < R * 1.9: x = tx + R * 2.05 if tx + R * 3.1 < im.width else tx - R * 2.05
                taken.append((x, y))
                d.ellipse((x - R - 2.5, y - R - 2.5, x + R + 2.5, y + R + 2.5), fill='#ffffff'); d.ellipse((x - R, y - R, x + R, y + R), fill='#ffb000')
                d.text((x, y + R * 0.04), str(n), font=font, fill='#1a1a1a', anchor='mm')
    im = im.quantize(256, method=Image.MAXCOVERAGE, kmeans=3, dither=Image.Dither.NONE) if im.width * im.height > 60000 else im
    f = f'{name}.png'; im.save(f'{WORK}/img/{f}', optimize=True); return f, im.width, im.height, width

# ------------------------------------------------------------------ the chapters: Markdown -> blocks
def rows(line): return [c.strip() for c in re.split(r'(?<!\\)\|', line.strip().strip('|'))]
def parse(text, slug, readme=False):
    out = []; lines = text.split('\n'); i = 0; fig = 0
    while i < len(lines):
        l = lines[i].rstrip()
        if not l.strip() or l.strip() == '---': i += 1; continue
        if l.startswith('```'):
            code = []; i += 1
            while not lines[i].startswith('```'): code.append(lines[i].rstrip()); i += 1
            out.append(('P', code)); i += 1; continue
        if m := re.match(r'^(#{1,4}) (.*)', l): out.append(({1: 'C', 2: 'H' if not readme else 'C', 3: 'S' if not readme else 'H', 4: 'S'}[len(m[1])], m[2])); i += 1; continue
        if m := re.match(r'^!\[(.*?)\]\((\S+)(.*?)\)$', l):
            if readme: i += 1; continue
            fig += 1; opts = dict(o.split('=') for o in m[3].split()); marks = []; i += 1
            while i < len(lines) and lines[i].startswith('@ '): a, t = lines[i][2:].split(' | ', 1); marks.append((a.strip(), t.strip())); i += 1
            pic = figure(m[2], tuple(int(v) for v in opts['crop'].split(',')) if 'crop' in opts else None, float(opts['w']) if 'w' in opts else None, marks, f'{slug}-{fig}')
            if pic: out.append(('F', (*pic, m[1], [t for _, t in marks])))
            continue
        if l.startswith(':::'):
            kind, _, title = l[3:].strip().partition(' '); title = title or {'limits': 'Limits', 'warn': 'Take care', 'tip': 'Tip', 'note': 'Note'}[kind]; body = []; i += 1
            while lines[i].strip() != ':::': body.append(lines[i]); i += 1
            out.append(('X', (kind, title, parse('\n'.join(body), slug)))); i += 1; continue
        if l.startswith('{{'): out += made(l.strip('{}')); i += 1; continue
        if l.lstrip().startswith('|'):
            t = []
            while i < len(lines) and lines[i].lstrip().startswith('|'):
                c = rows(lines[i]); i += 1
                if not all(re.match(r'^:?-+:?$', x) for x in c): t.append([x.replace('\\|', '|') for x in c])
            out.append(('R', t)); continue
        if m := re.match(r'^(\s*)(?:[-*]|(\d+)\.) (.*)', l):
            depth = len(m[1]) // 2; t = m[3]; i += 1
            while i < len(lines) and lines[i].startswith('  ' * (depth + 1)) and not re.match(r'^\s*([-*]|\d+\.) ', lines[i]) and lines[i].strip(): t += ' ' + lines[i].strip(); i += 1
            out.append(('N', (m[2], t)) if m[2] else ('B', (depth, t))); continue
        t = l.strip(); i += 1
        while i < len(lines) and lines[i].strip() and not re.match(r'^(#|```|!\[|:::|\{\{|\s*[-*] |\s*\d+\. |\s*\|)', lines[i]): t += ' ' + lines[i].strip(); i += 1
        out.append(('T', t))
    return out

# ------------------------------------------------------------------ made from the app itself
def sentence(t):
    """THE REGISTRY'S CAPITALS -> words easier to read; names, notes, commands and keys keep theirs"""
    keep = {'FX','LFO','ENV','BPM','MIDI','OFF','LED','AUTO','A','B','TABLE','TABLE BANK','SEND','FF','HOP','VOL','NOTE'}
    def w(m):
        x = m[0]
        if re.fullmatch(r'[0-9A-F]{2}|E[0-9A-FXY]{2}|[XY]|XX|XY|[A-Z]\d[0-9A-F]|SXX|&|C-\d', x) and x not in ('BE','AD'): return x.lower() if x in ('X','Y','XX','XY') else x
        return x if x in {'FX','BPM','MIDI','LED','AUTO','TABLE','BANK','SEND','FF','HOP','ON/OFF','FILL','V','J','H','L','W','CHOPPAGE'} else x.lower()
    s = re.sub(r"[A-Z0-9&]+(?:'[A-Z]+)?", w, t); s = re.sub(r'\bauto (a|b)\b', lambda m: 'AUTO ' + m[1].upper(), s, flags=re.I); s = re.sub(r'\bsend (a|b)\b', lambda m: 'SEND ' + m[1].upper(), s, flags=re.I)
    s = s.replace('hz', 'Hz').replace(' ms', ' ms'); s = re.sub(r'\b([0-9A-F]{2})-([0-9A-F]{2})\b', r'\1 to \2', s)
    return s[:1].upper() + s[1:]
def code_of(c):
    k = c['code']; e = c['examples'][0][0] if c['examples'] else k
    if len(k) == 2: return k + 'x'
    two = [p for p in c['parts'] if re.match(r'^[XY] ', p['label'])]
    return k + ('xy' if len(two) == 2 else 'xx')
GROUPS = [('Volume', 'C A EA EB 7 E7'), ('Pitch', '0 1 2 E1 E2 3 G 5 4 6 E4 I T E5'), ('Where the sample starts', '9 P S U'), ('Repeats and cuts', 'R E9 EC N E3 EF'), ('Timing and the song', 'M ED EE E6 F B D'),
          ('Pan', '8 E8'), ('Filters and tone', 'L H W Q O Z E0'), ('Chance and conditions', 'K ? X'), ('Echo and reverb throws', '! %'), ('Tables, phrases and chords', '$ & @ #'), ('Automation knobs', 'V J Y')]
def commands():
    by = {c['code']: c for c in DATA['commands']}; out = []; seen = set()
    for g, codes in GROUPS:
        t = [['Command', 'What it does', 'Try']]
        for k in codes.split():
            c = by[k]; seen.add(k); ex = []
            for v, d in c['examples'][:3]: ex.append(f"`{v}` {sentence(d.split(': ', 1)[-1])}")
            t.append([f"`{code_of(c)}` **{c['name'].capitalize()}**", sentence(c['what']), '<br>'.join(dict.fromkeys(ex))])
        out += [('H', g), ('R', t)]
    if left := [k for k in by if k not in seen]: errors.append('commands with no group in the manual: ' + ' '.join(left))
    return out
def keycap(k):
    word = lambda p: p.capitalize() if re.fullmatch(r'[A-Z]{2,}( [A-Z]{2,})*', p) else p
    return ' or '.join('the key left of `1`' if x.strip() == '`' else '`' + '+'.join(word(p) for p in x.strip().split('+')) + '`' for x in re.split(r' / (?!$)', k))
def shortcuts():
    out = []; g = None
    for k in DATA['shortcuts']:
        if k['group'] != g: g = k['group']; out += [('H', g.capitalize()), ('R', [['Keys', 'What they do', 'Where']])]
        keys = k['keys']; pc = k.get('pc'); extra = '' if pc is None or pc == '-' else f' (Windows: {keycap(pc)})' if pc != keys else ''
        out[-1][1].append([keycap(keys) if keys != 'ESC / \\' else '`Esc` or `\\`', k['what'] + extra + (' (Mac only)' if pc == '-' else ''), k['where'].capitalize() or 'Anywhere'])
    return out
def made(what):
    if what == 'commands': return commands()
    if what == 'shortcuts': return shortcuts()
    if what == 'table': return [('R', [['Command', 'In a table row']] + [[f"`{t['code']}` **{t['name'].capitalize()}**", sentence(re.sub('^IN A TABLE: ', '', t['what']))] for t in DATA['table']])]
    if what == 'choppage': return [('R', [['Command', 'On CHOPPAGE']] + [[f"`{c['code']}` **{c['chopName'].capitalize()}**", sentence(c['chopWhat'])] for c in DATA['commands'] if 'chopName' in c])]
    errors.append('unknown {{' + what + '}}'); return []

# every `Cmd+...` key and every command a chapter shows must be one the app has
def check(name, text):
    known = set()
    for k in DATA['shortcuts']:
        for x in re.split(r' / ', k['keys'] + ' / ' + (k.get('pc') or '')): known.add(x.strip().lower())
    codes = {c['code'][0] for c in DATA['commands']} | {'>', '~'}
    for m in re.finditer(r'`((?:Cmd|Shift|Alt|Ctrl)\+[^`]+|F[1-9]\d?)`', text):
        if m[1].lower() not in known: errors.append(f'{name}: `{m[1]}` is not in the app\'s shortcuts')
    for m in re.finditer(r'`([A-Z&!%$?@#>~])([0-9A-Fxy]{2})`', text):
        if m[1] not in codes: errors.append(f'{name}: no command {m[0]}')
    if re.search(r'track grid|heritage skin|mutator skin|other skins?', text, re.I): errors.append(f'{name}: names something that is not in the app')

# ------------------------------------------------------------------ HTML
def inline(t):
    t = esc(t).replace('&lt;br&gt;', '<br>'); t = re.sub(r'\[([^\]]+)\]\([^)]+\)', r'\1', t)
    t = re.sub(r'`([^`]+)`', lambda m: '<code>' + m[1] + '</code>', t); return re.sub(r'\*\*(.+?)\*\*', r'<b>\1</b>', t)
def to_html(blocks, slug):
    o = []; i = 0; h = 0
    while i < len(blocks):
        k, v = blocks[i]
        if k == 'C': o.append(f'<h1 id="{slug}">{inline(v)}</h1>')
        elif k == 'H': h += 1; o.append(f'<h2 id="{slug}-{h}">{inline(v)}</h2>')
        elif k == 'S': o.append(f'<h3>{inline(v)}</h3>')
        elif k == 'T': o.append(f'<p>{inline(v)}</p>')
        elif k in 'BN':
            tag = 'ul' if k == 'B' else 'ol'; start = '' if k == 'B' else f' start="{v[0]}"'; o.append(f'<{tag}{start}>')
            while i < len(blocks) and blocks[i][0] == k: o.append(f'<li>{inline(blocks[i][1][1])}</li>'); i += 1
            o.append(f'</{tag}>'); continue
        elif k == 'P': o.append('<pre>' + esc('\n'.join(v)) + '</pre>')
        elif k == 'R': o.append('<table><thead><tr>' + ''.join(f'<th>{inline(c)}</th>' for c in v[0]) + '</tr></thead><tbody>' + ''.join('<tr>' + ''.join(f'<td>{inline(c)}</td>' for c in r) + '</tr>' for r in v[1:]) + '</tbody></table>')
        elif k == 'X': o.append(f'<div class="box {v[0]}"><b class="t">{inline(v[1])}</b>{to_html(v[2], slug + "-x")}</div>')
        elif k == 'F':
            f, w, hh, share, cap, marks = v
            o.append(f'<figure><img src="img/{f}" width="{w}" height="{hh}" style="width:{share * 100:.0f}%" alt="{esc(cap)}" loading="lazy"><figcaption>{inline(cap)}</figcaption>' + (('<ol class="marks">' + ''.join(f'<li>{inline(t)}</li>' for t in marks) + '</ol>') if marks else '') + '</figure>')
        i += 1
    return '\n'.join(o)
import base64
def face(name, file, weight):
    return f"@font-face{{font-family:'{name}';font-weight:{weight};src:url(data:font/ttf;base64,{base64.b64encode(open(ROOT + '/Resources/fonts/' + file, 'rb').read()).decode()}) format('truetype')}}"
CSS = face('AH', 'AtkinsonHyperlegible-Regular.ttf', 400) + face('AH', 'AtkinsonHyperlegible-Bold.ttf', 700) + face('JM', 'JetBrainsMono-Bold.ttf', 700) + '''
:root{--ink:#1a1a1a;--head:#0b4a6b;--rule:#c9c4b6}
*{box-sizing:border-box} body{margin:0;font:400 18px/1.6 AH,Verdana,sans-serif;color:var(--ink);background:#fdfbf5;text-align:left;hyphens:none}
h1,h2,h3{color:var(--head);line-height:1.25;font-weight:700} h1{font-size:1.9em;margin:0 0 .7em;padding-bottom:.25em;border-bottom:4px solid var(--head)} h2{font-size:1.35em;margin:1.7em 0 .5em} h3{font-size:1.1em;margin:1.3em 0 .4em}
p{margin:0 0 .85em;max-width:44em} ul,ol{margin:0 0 1em;padding-left:1.6em;max-width:43em} li{margin:.32em 0} code{font:700 .88em JM,monospace;background:#f0f0f0;border:1px solid #d8d8d8;border-radius:4px;padding:.05em .32em;white-space:nowrap}
pre{font:700 .86em/1.5 JM,monospace;background:#f0f0f0;color:#1a1a1a;border:1px solid var(--rule);border-radius:6px;padding:.8em 1em;margin:0 0 1.2em;white-space:pre;overflow-x:auto;break-inside:avoid}
table{border-collapse:collapse;margin:0 0 1.3em;width:100%} th,td{text-align:left;vertical-align:top;padding:.45em .7em;border-bottom:1px solid var(--rule)} th{background:#e6e9ec;border-bottom:2px solid var(--head)} tr{break-inside:avoid}
.box{border-left:7px solid var(--head);background:#eaf3f8;border-radius:5px;padding:.8em 1.1em .35em;margin:0 0 1.3em;break-inside:avoid;max-width:46em} .box.warn{border-color:#a8480a;background:#fdf0e2} .box.limits{border-color:#5a5a5a;background:#f0f0f0} .box .t{display:block;margin-bottom:.35em;font-size:1.05em}
figure{margin:0 0 1.6em;break-inside:avoid} figure img{display:block;height:auto;border:1px solid #9a9a9a;border-radius:4px} figcaption{font-weight:700;margin:.5em 0 .4em;color:#3a3a3a}
.marks{list-style:none;counter-reset:m;padding:0;max-width:none;columns:2;column-gap:2.2em} .marks li{counter-increment:m;position:relative;padding-left:2.1em;margin:0 0 .5em;break-inside:avoid;line-height:1.45} .marks li:before{content:counter(m);position:absolute;left:0;top:.02em;width:1.5em;height:1.5em;border-radius:50%;background:#ffb000;color:#1a1a1a;font-weight:700;text-align:center;line-height:1.5em;font-size:.95em}
'''
WEB = '''#side{position:fixed;left:0;top:0;bottom:0;width:320px;overflow-y:auto;background:#eef1f3;border-right:1px solid var(--rule);padding:18px} #side h4{margin:0 0 10px;color:var(--head);font-size:1.15em} #side a{display:block;color:var(--ink);text-decoration:none;padding:.32em .5em;border-radius:4px} #side a:hover,#side a.on{background:#d5e8f2;font-weight:700} #side a.pdf{color:var(--head);text-decoration:underline}
#q{width:100%;font:400 1em AH,sans-serif;padding:.5em .6em;border:2px solid var(--head);border-radius:5px;margin-bottom:.5em;background:#fff;color:#1a1a1a} #n{font-size:.9em;min-height:1.5em;margin-bottom:.4em}
main{margin-left:320px;padding:36px 48px 90px;max-width:1240px} section{margin-bottom:90px} mark{background:#ffe58a;color:#1a1a1a} mark.now{background:#ffb000}
@media(max-width:900px){#side{position:static;width:auto} main{margin:0;padding:20px} .marks{columns:1}}'''
JS = '''const q=document.getElementById('q'),n=document.getElementById('n'),secs=[...document.querySelectorAll('section')],links=[...document.querySelectorAll('#side a.c')];let hits=[],at=-1;
function clear(){document.querySelectorAll('mark').forEach(m=>{const p=m.parentNode;p.replaceChild(document.createTextNode(m.textContent),m);p.normalize()})}
function go(i){if(!hits.length)return;if(at>=0&&hits[at])hits[at].classList.remove('now');at=(i%hits.length+hits.length)%hits.length;hits[at].classList.add('now');hits[at].scrollIntoView({block:'center'});n.textContent=(at+1)+' of '+hits.length+' (Enter: next)'}
function find(){clear();hits=[];at=-1;const t=q.value.trim().toLowerCase();if(t.length<2){links.forEach(a=>a.hidden=false);n.textContent='';return}
secs.forEach((s,k)=>{const w=document.createTreeWalker(s,NodeFilter.SHOW_TEXT),ns=[];while(w.nextNode())ns.push(w.currentNode);let c=0;ns.forEach(x=>{let i,s0=x.nodeValue;const f=document.createDocumentFragment();let from=0,l=s0.toLowerCase();if(l.indexOf(t)<0)return;while((i=l.indexOf(t,from))>=0){f.append(s0.slice(from,i));const m=document.createElement('mark');m.textContent=s0.slice(i,i+t.length);f.append(m);hits.push(m);c++;from=i+t.length}f.append(s0.slice(from));x.parentNode.replaceChild(f,x)});links[k].hidden=!c});
if(hits.length)go(0);else n.textContent='Not found'}
let d;q.addEventListener('input',()=>{clearTimeout(d);d=setTimeout(find,180)});q.addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();go(at+(e.shiftKey?-1:1))}if(e.key==='Escape'){q.value='';find()}});
addEventListener('keydown',e=>{if((e.key==='/'||(e.key==='f'&&(e.metaKey||e.ctrlKey)))&&document.activeElement!==q){e.preventDefault();q.focus();q.select()}});
new IntersectionObserver(es=>es.forEach(e=>{if(e.isIntersecting){links.forEach((a,k)=>a.classList.toggle('on',secs[k]===e.target))}}),{rootMargin:'-20% 0px -70% 0px'}).observe&&(o=>secs.forEach(s=>o.observe(s)))(new IntersectionObserver(es=>es.forEach(e=>{if(e.isIntersecting)links.forEach((a,k)=>a.classList.toggle('on',secs[k]===e.target))}),{rootMargin:'-20% 0px -70% 0px'}));'''
PRINT = '''@page{size:A4;margin:17mm 16mm 19mm} body{background:#fff;font-size:12pt;line-height:1.5} main{padding:0} section{break-before:page} h2,h3{break-after:avoid} p,li{orphans:2;widows:2} .marks{columns:2;font-size:11.5pt} td,th{padding:.36em .5em} code{font-size:.86em} pre{font-size:10.5pt} figure{margin-bottom:1.1em}
.cover{height:240mm;display:flex;flex-direction:column;justify-content:center;break-after:page} .cover h1{font-size:40pt;border:0;margin:0 0 4mm} .cover p{font-size:16pt;max-width:none} .cover img{width:100%;border:1px solid #9a9a9a;border-radius:4px;margin:8mm 0} .toc a{color:var(--ink);text-decoration:none;display:flex;gap:.6em;padding:.24em 0;font-size:13pt} .toc b{color:var(--head);min-width:1.8em}'''

# ------------------------------------------------------------------ what HELP reads: one line a piece, its kind first
def to_help(blocks, title):
    o = []; clean = lambda t: re.sub(r'\[([^\]]+)\]\([^)]+\)', r'\1', t).replace('<br>', ' ').replace('\t', ' ')
    ascii_ = lambda t: t.replace('→', '>').replace('←', 'Left').replace('↑', 'Up').replace('↓', 'Down').replace('▲', 'Up').replace('▼', 'Down').replace('▶ ', '').replace('▶', '').replace('●', '').replace('☰', 'The menu').replace('−', '-').replace('♭', 'b').replace('₂', '2').replace('⌫', 'Backspace')
    c = lambda t: ascii_(clean(t)); num = 0
    for k, v in blocks:
        if k == 'C': o.append('C ' + title)
        elif k in 'HST': o.append(f'{k} ' + c(v))
        elif k == 'B': o.append(f'B {v[0]}\t{c(v[1])}')
        elif k == 'N': o.append(f'N {v[0]}\t{c(v[1])}')
        elif k == 'P': o += ['P ' + ascii_(l or ' ') for l in v]; o.append('- ')
        elif k == 'R': o.append('R ' + '\t'.join(c(x) for x in v[0])); o += ['r ' + '\t'.join((c(x) for x in (r + [''] * len(v[0]))[:len(v[0])])) for r in v[1:]]; o.append('- ')
        elif k == 'X':
            o.append(f'X {v[0]}\t{c(v[1])}')
            for kk, vv in v[2]: o.append(f'X {v[0]}\t' + ('- ' if kk == 'B' else '') + c(vv[1] if kk in 'BN' else vv))
            o.append('- ')
        elif k == 'F':
            f, w, hh, share, cap, marks = v; o.append(f'F {f}\t{w}\t{hh}\t{share:.2f}\t{c(cap)}'); o += [f'K {n}\t{c(t)}' for n, t in enumerate(marks, 1)]; o.append('- ')
    return o

# ------------------------------------------------------------------ all of it
chapters = []
for f in sorted(os.listdir(SRC + '/chapters')):
    t = open(f'{SRC}/chapters/{f}').read(); check(f, t); slug = f[:-3]; b = parse(t, slug); chapters.append((slug, b[0][1], b))
version = DATA['version']
nav = ''.join(f'<a class="c" href="#{s}">{n}. {esc(t)}</a>' for n, (s, t, _) in enumerate(chapters, 1))
body = ''.join(f'<section>{to_html(b, s)}</section>' for s, t, b in chapters)
page = lambda title, css, inner: f'<!DOCTYPE html><html lang="en-GB"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>{title}</title><style>{CSS}{css}</style></head><body>{inner}</body></html>'
open(WORK + '/index.html', 'w').write(page('Twisted Tracker manual', WEB, f'<nav id="side"><h4>Twisted Tracker {version}</h4><input id="q" placeholder="Type to search" aria-label="Search the manual"><div id="n" role="status"></div>{nav}<h4 style="margin-top:22px">To print</h4><a class="pdf" href="Twisted-Tracker-Manual.pdf">The manual</a><a class="pdf" href="Twisted-Tracker-Keys.pdf">Keyboard guide</a><a class="pdf" href="Twisted-Tracker-FX-Commands.pdf">FX commands</a></nav><main>{body}</main><script>{JS}</script>'))
cover = figure('m_playing', None, 1.0, [], 'cover')
toc = '<section class="toc"><h1>Contents</h1>' + ''.join(f'<a href="#{s}"><b>{n}</b>{esc(t)}</a>' for n, (s, t, _) in enumerate(chapters, 1)) + '</section>'
open(WORK + '/print.html', 'w').write(page('Twisted Tracker manual', PRINT, f'<main><div class="cover"><h1>Twisted Tracker</h1><p>The illustrated manual &middot; version {version}</p><img src="img/{cover[0]}"><p>A tracker for jungle, drum &amp; bass and hardcore.</p></div>{toc}{body}</main>'))
one = lambda slug: next((b for s, t, b in chapters if s.endswith(slug)))
small = PRINT + 'section{break-before:auto} body{font-size:11.5pt} h2{margin-top:1.1em}'
keys = shortcuts()
open(WORK + '/keys.html', 'w').write(page('Twisted Tracker keyboard guide', small, '<main><h1>Keyboard guide</h1><p>Every key in Twisted Tracker ' + version + '. <code>Cmd</code> is <code>Ctrl</code> on Windows. <b>Where</b> says the only place a key does this.</p>' + to_html([b for b in one('keyboard') if b[0] == 'R'][1:2], 'k').replace('<table>', '<h2>Ten to learn first</h2><table>', 1) + to_html(keys, 'kk') + '</main>'))
open(WORK + '/fx.html', 'w').write(page('Twisted Tracker FX commands', small, '<main>' + to_html(one('fx-reference'), 'f') + '</main>'))
helpl = []
for n, (s, t, b) in enumerate(chapters, 1): helpl += to_help(b, f'{n:02d} {t}')
# README.md's chapters: the long reference, after the manual's own
skip = {'Install (no building needed)', 'Help inside the app', 'The screen', 'Keys', 'Effect commands', 'Credits', 'Files', 'Building', 'Animated logo', 'Colour schemes'}
for part in re.split(r'\n(?=## )', open(ROOT + '/README.md').read())[1:]:
    name = part[3:part.index('\n')].strip()
    if name in skip: continue
    short = re.sub(r':.*| \(.*', '', name); helpl += to_help(parse(part, 'ref', True), 'Reference: ' + short)
if errors: print('\n'.join('ERROR ' + e for e in errors)); sys.exit(1)
with zipfile.ZipFile(OUT + '/help.zip', 'w', zipfile.ZIP_DEFLATED) as z:
    def put(name, data): i = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)); i.compress_type = zipfile.ZIP_DEFLATED if name.endswith('.txt') else zipfile.ZIP_STORED; z.writestr(i, data)
    put('help.txt', '\n'.join(helpl))
    for f in sorted({l[2:].split('\t')[0] for l in helpl if l.startswith('F ')}): put('img/' + f, open(f'{WORK}/img/{f}', 'rb').read())
figs = sum(1 for l in helpl if l.startswith('F ')); words = sum(len(l.split()) for l in helpl)
print(f'manual: {len(chapters)} chapters, {figs} figures, {len(DATA["commands"])} commands, {len(DATA["shortcuts"])} shortcuts; HELP {sum(1 for l in helpl if l[0] == "C")} chapters, {words} words; help.zip {os.path.getsize(OUT + "/help.zip") / 1e6:.1f} MB')
