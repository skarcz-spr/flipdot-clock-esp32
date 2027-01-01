# Offsets from time_zone_test.cpp against the time zone database of Python
import sys
from zoneinfo import ZoneInfo;import datetime as D
b={};n=0;c={}
for l in open("out/zones.txt"):
    z,t,o=l.split();n+=1;Z=c.setdefault(z,ZoneInfo(z))
    if D.datetime.fromtimestamp(int(t),Z).utcoffset().total_seconds()/60!=int(o):b.setdefault(z,[]).append(t)
print("zones:",n,"moments,",{k:(len(v),v[0]) for k,v in b.items()} or "all equal")
sys.exit(bool(b) or n < 2000000)
