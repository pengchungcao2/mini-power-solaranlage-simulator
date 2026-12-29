import re,collections,sys
rows=[l for l in open(sys.argv[1]) if l.startswith('open')]
c=collections.Counter(); ex={}; area=collections.Counter()
for l in rows:
    g=float(re.search(r'gap ([+-][\d.]+)',l).group(1))
    if abs(g)>=float(sys.argv[2]) : continue
    m=re.search(r'open ([\d.]+) cm2.*\)  (\w+)#\d+ (\w+) .*\| (\w+)#\d+ (\w+) ',l)
    k=(m.group(2),m.group(3),m.group(4),m.group(5)); c[k]+=1; area[k]+=float(m.group(1)); ex.setdefault(k,l)
print('rows',len(rows))
for k,n in sorted(c.items(),key=lambda kv:-area[kv[0]]): print(n,'total %.0f cm2'%area[k],k,'\n    ',ex[k].strip()[:300])
