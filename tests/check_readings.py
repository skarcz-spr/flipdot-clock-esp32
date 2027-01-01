# Counts the statistics, charts and CSV again from the list of readings (see readings.cpp)
import json,sys,datetime as D
from zoneinfo import ZoneInfo
from statistics import median
Z=ZoneInfo("Europe/Warsaw");bad={};tot=0
def loc(m):return D.datetime.fromtimestamp(m*60,Z)
def w(k,*a):
    bad.setdefault(k,[]).append(a)
p=sys.argv[1];log=[];snaps=[]
for l in open(f"out/p{p}.log"):
    if l[0]!="#":log.append(tuple(map(int,l.split())))
log=sorted(set(log));L={};[L.setdefault(e[0],[]).append(e) for e in log]
mins=[e[0] for e in log];import bisect
lo=loc_h={m:loc(m) for m in set(mins)}
oldest=mins[0]
rnd=lambda s,n:(s+n//2)//n
for l in open(f"out/p{p}.json"):
    now,h,js=l.split(" ",2);now=int(now)//60;d=json.loads(js);tot+=1
    if now<1e6:
        if d["known"]!=0 or d["rows"] or any(b!=-1 for b in d["bars"]):w("unknown time",d)
        continue
    H={"168":168,"720":720}.get(h,24);st=now-H*60
    i,j=bisect.bisect_right(mins,st),bisect.bisect_right(mins,now);R=log[i:j]
    if not R: 
        if now>oldest:w("no data",now)
        continue
    lim=d["limit"];co=[e[1] for e in R]
    if d["min"]!=[min(e[k] for e in R) for k in(1,2,3)] or d["max"]!=[max(e[k] for e in R) for k in(1,2,3)]:w("min/max",now,h)
    nl=loc(now);day=nl.date() if nl.hour>=8 else nl.date()-D.timedelta(1)
    f=lambda hh:int(D.datetime(day.year,day.month,day.day,hh,tzinfo=Z).timestamp())//60
    if d["from"]!=f(8) or d["to"]!=f(20):w("day limits",now,d["from"],f(8))
    DR=[e for e in R if f(8)<=e[0]<f(20)] if H==24 else [e for e in R if 8<=lo[e[0]].hour<20]
    av=lambda r:rnd(sum(e[1] for e in r),len(r)) if r else -1
    if d["avg"]!=[av(DR),av(R)]:w("average",now,h,d["avg"],av(DR),av(R))
    if d["top"]!=[max([e[1] for e in DR],default=0),max(co)]:w("highest",now,h,d["top"])
    if d["above"]!=[sum(e[1]>lim for e in DR),sum(e[1]>lim for e in R)]:w("minutes above",now,h)
    # alerts, counted again from the earlier day
    a=False;win=[];n=[0,0];last=None;ds=set(DR)
    for e in log[bisect.bisect_left(mins,st-1440):j]:
        if last is not None and e[0]>last+5:win=[];a=False
        last=e[0];win=(win+[e[1]])[-10:]
        if len(win)<10:continue
        m=int(median(win))
        if m>lim:
            if not a and e[0]>st:n[1]+=1;n[0]+=e in ds
            a=True
        elif m<=lim-100:a=False
    if d["alerts"]!=n:w("alerts",now,h,d["alerts"],n)
    nb={24:24,168:28,720:30}[H];bs=H*60//nb;B=[-1]*nb
    for e in R:k=(e[0]-st-1)//bs;B[k]=max(B[k],e[1])
    if d["bars"]!=B:w("bars",now,h)
    step={24:6,168:42,720:1440}[H];P={}
    for e in R:P.setdefault((e[0]-st-1)//step,[]).append(e)
    rows=[[min(now,st+1+k*step+step//2),rnd(sum(e[1] for e in r),len(r)),rnd(sum(e[2]+400 for e in r),len(r))-400,rnd(sum(e[3] for e in r),len(r))] for k,r in sorted(P.items())]
    if d["rows"]!=rows or d["step"]!=step:w("lines",now,h)
    if d["last"]!=list(R[-1]):w("last",now,d["last"],R[-1])
c=0
for part in open(f"out/p{p}.csvs",newline="").read().split("#")[1:]:
    hd,_,body=part.partition("\n");now,pc,calls=map(int,hd.split());now//=60;c+=1
    if pc!=100 or calls:w("csv progress",now,pc,calls)
    R=log[bisect.bisect_left(mins,now-43200):bisect.bisect_right(mins,now)]
    want="time,co2_ppm,temperature_c,humidity_percent\r\n"+"".join(f"{lo[e[0]]:%Y-%m-%d %H:%M},{e[1]},{'-' if e[2]<0 else ''}{abs(e[2])//10}.{abs(e[2])%10},{e[3]}\r\n" for e in R)
    if body!=want:
        A,B_=body.split("\r\n"),want.split("\r\n");q=next((x for x in zip(A,B_) if x[0]!=x[1]),None);w("csv",now,len(A),len(B_),q)
print(f"part {p}: {len(log)} readings {loc(mins[0]):%d %b %Y}-{loc(mins[-1]):%d %b %Y}, {tot} answers, {c} csv files,",{k:(len(v),v[:2]) for k,v in bad.items()} or "all equal")
sys.exit(bool(bad) or tot<400 or c<9)
