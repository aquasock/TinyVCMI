#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How long the computer players' turns take, from a run with PROFILE_TIMELINE=2.

    tools/profile_turns.py LOG...

For each AI turn: the day, the player, its length and the file requests lost in
it (one that reaches the console was not recognised by TinyTang, core-log entry
54).  Then the mean, and the spans of the whole run added up by name (the TVSA
lines of firmware/rt/include/tv_profile.h), ordered by their own work.  Spans
nest, so their times overlap.  core-log entry 54 gives the build that runs one.
"""
import re,sys
if len(sys.argv) < 2:
    sys.exit(__doc__)
for f in sys.argv[1:]:
    T=open(f,'rb').read().replace(b'\r',b'').decode(errors='replace').split('\n')
    lost=0;rows=[];own=[];mark=0;who=('?','0')
    for l in T:
        if 'TinyVCMI FILE' in l: lost+=1
        m=re.search(r'\((\w+)\) starting turn, day (\d+)',l)
        if m: who=m.groups();mark=lost
        m=re.search(r'makeTurn took (\d+) ms',l)
        if m: rows.append((int(who[1]),who[0],int(m[1])/1000,lost-mark))
        m=re.search(r'TVSP ai\.turn at=(\d+) n=(\d+) own=(\d+)',l)
        if m: own.append((int(m[1]),int(m[2]),int(m[3])))
    print('==',f)
    for r in rows: print('  day %d %-7s %6.1f s  lost requests %d'%r)
    n=len(rows);t=sum(r[2] for r in rows);k=sum(r[3] for r in rows)
    print(f'  {n} turns, mean {t/n:.1f} s, AI own {sum(o[2] for o in own)/1000/max(1,len(own)):.2f} s, lost {k}; whole run lost {lost}, retries',re.findall(r'retries=(\d+)','\n'.join(T))[-1])
    s={}
    for nm,c,ms,o,mx in re.findall(r'TVSA (\S+) c=(\d+) n=(\d+) own=(\d+) max=(\d+)','\n'.join(T)):
        a=s.setdefault(nm,[0,0,0,0]);a[0]+=int(c);a[1]+=int(ms);a[2]+=int(o);a[3]=max(a[3],int(mx))
    print('  name count total own max')
    for nm,a in sorted(s.items(),key=lambda x:-x[1][2])[:22]: print(f'  {nm:46}',*a)
