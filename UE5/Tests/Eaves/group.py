# Groups the findings of the eaves check by the two source lines involved.
import re,sys,collections
kinds=sys.argv[2].split(',') if len(sys.argv)>2 else ['coplanar','pierce','proud']
floor=float(sys.argv[3]) if len(sys.argv)>3 else 0.
C=collections.OrderedDict()
part=re.compile(r'(\S+):(\d+) (\w+) ([0-9a-f]{6}) o(\d)')
for l in open(sys.argv[1]):
    kind=l.split(' ',1)[0]
    if kind not in kinds: continue
    ps=part.findall(l)
    if kind=='proud':
        m=float(re.search(r'above ([\d.]+)',l).group(1)); key=(kind,'%s:%s %s'%ps[0][:3],'')
    else:
        a,b=ps[0],ps[1]
        cross=' other-house' if {a[4],b[4]}=={'0','1'} else ''
        key=(kind,'%s:%s %s'%a[:3],'%s:%s %s'%b[:3]+cross)
        m=float(re.search(r'through ([\d.]+)',l).group(1)) if kind=='pierce' else float(re.search(r'area ([\d.]+)',l).group(1)) if kind=='coplanar' else float(re.search(r'deep ([\d.]+)',l).group(1))
    if m<floor: continue
    scene=l.split(' ')[1]
    e=C.setdefault(key,[0,0.,set(),l.strip()])
    e[0]+=1; e[2].add(scene)
    if m>e[1]: e[1]=m; e[3]=l.strip()
print('classes',len(C))
for k,e in sorted(C.items(),key=lambda kv:(kv[0][0],-kv[1][1])):
    print('%-8s max %7.2f  n %5d  scenes %3d  %s | %s'%(k[0],e[1],e[0],len(e[2]),k[1],k[2]))
    if '-v' in sys.argv: print('      ',e[3][:420])
