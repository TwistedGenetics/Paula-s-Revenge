#!/usr/bin/env python3
"""Checks the PW-WP3 prototype: the Song Notes.md rules (run as they are in the HTML, under node) and the clickable flows (Chrome).
Usage: test_poc.py [chrome path]. The rules are the specification for the C++ version; nothing here touches the app."""
import json, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); HTML = os.path.join(HERE, 'Paula_POLAR_Storage_POC.html')
rules = re.search(r'/\*RULES-BEGIN\*/(.*?)/\*RULES-END\*/', open(HTML, encoding='utf-8').read(), re.S).group(1)
JS = rules + r'''
let n=0,bad=[];const ok=(c,m)=>{n++;if(!c)bad.push(m)};
// 1. every combination of saved / app / file / known older versions: a write or a take never drops words nobody has seen
const T=['','A','B','C','A\nB'],X=[null,{ok:false,text:''},...T.map(text=>({ok:true,text}))];
function table(rule,ok){for(const b of T)for(const a of T)for(const e of X)for(let m=0;m<32;m++){const old=T.filter((_,i)=>m>>i&1),r=rule(b,a,e,old),w=JSON.stringify([b,a,e,old,r]);
 if(r==='write')ok(e===null||e.ok&&e.text===b,'overwrites an unseen file '+w);
 if(r==='take')ok(a===b&&!old.includes(e.text),'drops app edits or takes an old file '+w);
 if(e&&!e.ok)ok(r==='wait','acts on an unreadable file '+w);
 if(e&&e.ok&&e.text!==b&&e.text!==a&&a!==b)ok(r!=='write'&&r!=='take','both changed, not asked '+w);}}
// 2. two computers and a phone, editing, saving and syncing in any order. A sync that would replace an unseen version leaves a conflict
// copy (as the cloud services do). Every line typed must be in a file, in the app, in a saved song's own notes or in Versions
function runs(rule,ok){let seed=7;const rnd=k=>(seed=(seed*1103515245+12345)%2147483648)%k;
for(let run=0;run<4000;run++){let id=0,cloud='start';const typed=new Set(),kept=[],P=[0,1].map(()=>({base:'start',app:'start',ext:'start',seen:'start',old:[]}));
 const save=p=>{const r=rule(p.base,p.app,{ok:true,text:p.ext},p.old);if(r==='write'){p.old.push(p.base);p.ext=p.app;p.base=p.app}else if(r==='same')p.base=p.app;else{kept.push(p.app,p.ext);const m=r==='take'?p.ext:mergeNotes(p.base,p.app,p.ext).text;p.old.push(p.base);p.base=p.ext;p.app=m}};
 for(let s=0;s<16;s++){const p=P[rnd(2)],line='line'+(++id);switch(rnd(5)){case 0:p.app+='\n'+line;typed.add(line);break;case 1:save(p);break;
  case 2:if(p.ext!==p.seen){if(p.seen===cloud)cloud=p.ext;else{kept.push(p.ext);p.ext=cloud}p.seen=cloud}break;
  case 3:if(p.ext!==p.seen&&cloud!==p.seen)kept.push(p.ext);if(p.ext===p.seen||cloud!==p.seen)p.ext=p.seen=cloud;break;
  case 4:cloud+='\n'+line;typed.add(line);break}}
 const all=new Set([cloud,...kept,...P.flatMap(p=>[p.app,p.ext,p.base])].flatMap(t=>t.split('\n')));for(const l of typed)ok(all.has(l),'run '+run+' lost '+l)}}
table(notesRule,ok);runs(notesRule,ok);
// planted controls: two plausible wrong rules must be caught by both checks
const caught=[];for(const wrong of [(b,a,e)=>e&&e.ok&&e.text===a?'same':'write',(b,a,e)=>!e||!e.ok?'write':e.text===a?'same':e.text===b?'write':'take']){let t=0,lost=0;table(wrong,c=>{t+=c?0:1});runs(wrong,c=>{lost+=c?0:1});caught.push([t,lost])}
ok(caught[0][0]>0&&caught[0][1]>0&&caught[1][0]>0,'a planted wrong rule passed '+JSON.stringify(caught));
// 3. joining keeps every added line once, follows one-sided changes, keeps both where both changed
const M=(b,a,c)=>mergeNotes(b,a,c).text;ok(M('a\nb','a\nx\nb','a\nb\ny')==='a\nx\nb\ny','adds');ok(M('a\nb','a','a\nb')==='a','removal');ok(M('a\nb\nc','a\nB\nc','a\nb\nc')==='a\nB\nc','one side');
ok(M('a\nb\nc','a\nX\nc','a\nY\nc')==='a\nX\nY\nc'&&mergeNotes('a\nb\nc','a\nX\nc','a\nY\nc').both===1,'both changed');ok(M('é ☂','é ☂\n日本','é ☂\nñ')==='é ☂\n日本\nñ','unicode');
ok(notesRule('a\nb','a\nb',{ok:true,text:'\uFEFFa\r\nb\r\n'})==='same','Windows line ends');ok(notesRule('a','a',{ok:true,text:'x'.repeat(20001)})==='wait','too long is left alone');
console.log(JSON.stringify({n,caught,bad:bad.slice(0,5),nb:bad.length}))'''
r = json.loads(subprocess.run(['node', '-e', JS], capture_output=True, text=True, check=True).stdout)
print('notes rules: %d checks, %d failed; planted wrong rules caught (table, runs): %s' % (r['n'], r['nb'], r['caught']), *r['bad'], sep='\n  ' if r['nb'] else ' ')
from playwright.sync_api import sync_playwright
fails = r['nb']; done = 0
with sync_playwright() as p:
    b = p.chromium.launch(executable_path=sys.argv[1] if len(sys.argv) > 1 else '/usr/bin/google-chrome'); g = b.new_page(viewport={'width': 1440, 'height': 1000}); errs = []
    g.on('pageerror', lambda e: errs.append(str(e))); g.goto('file://' + HTML)
    def a(x): g.evaluate('x=>act(x)', x)
    def check(name, c):
        global fails, done
        done += 1; fails += 0 if c else 1; print(('ok    ' if c else 'FAIL  ') + name)
    t = lambda: g.inner_text('#app')
    a('v:locations'); a('drive'); check('an unplugged drive is named, OPEN is off', 'NOT CONNECTED' in t() and g.locator('[data-a="open:songs"]').is_disabled()); a('drive')
    g.click('[data-a="change:arch"]'); g.click('text=A LOCKED USB STICK'); check('a folder it may not write to changes nothing', 'CAN\'T BE USED' in t() and g.evaluate("!S.locs.find(l=>l.k=='arch').p")); a('x')
    g.click('[data-a="change:arch"]'); g.click('[data-a="set:arch|STUDIO SSD"]'); check('a change says the old files stay', 'stay in' in t()); a('x'); g.click('[data-a="reset:arch"]'); check('RESET goes back to the default', g.evaluate("!S.locs.find(l=>l.k=='arch').p"))
    g.click('#menuBtn'); g.click('text=Collect All & Save...'); check('the missing wavetable is said before collecting', "can't be found" in t())
    g.click("text=SEE WHAT'S MISSING"); g.click('text=FIND IT...'); check('found: the page says so', 'EVERYTHING THE SONG NEEDS WAS FOUND' in t())
    a('collect'); g.wait_for_timeout(700); g.click('text=STOP >> nth=-1'); check('STOP leaves no archive', 'No archive was made' in t()); a('x')
    a('collect'); g.wait_for_selector('text=COMPLETE AND CHECKED', timeout=15000); check('the finish says complete and checked', True); a('x')
    a('noinst'); check('no installer: its switch is off and it can be chosen', g.locator('[data-a="inc:installer"]').is_disabled() and 'CHOOSE IT' in t())
    a('phone'); check('an outside edit is offered, not applied', 'CHANGED OUTSIDE' in t() and 'train' not in g.input_value('#ta')); a('take'); check('shown when asked', 'train' in g.input_value('#ta'))
    a('both'); a('cmp'); a('join'); v = g.input_value('#ta'); check('JOIN keeps both sides\' lines', all(x in v for x in ('train', 'mono checked', 'without the ride'))); a('save'); check('then SAVE puts them in step', 'IN STEP' in t())
    a('part'); a('save'); check('a half-synced file is left alone by SAVE', g.evaluate('S.ext===false')); check('no script errors', not errs)
print('flows: %d checks' % done); print('PASSED' if not fails else 'FAILED %d' % fails); sys.exit(1 if fails else 0)
