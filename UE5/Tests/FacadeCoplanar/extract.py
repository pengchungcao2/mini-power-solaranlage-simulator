import os,sys
S=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','Source','Solarwerk','')
OUT=sys.argv[1] if len(sys.argv)>1 else '.'
def read(n): return open(S+n,encoding='utf-8-sig').read().replace('\r\n','\n')
art=read('SolarArt.cpp'); joi=read('SolarJoinery.inl'); ext=read('SolarExterior.inl'); win=read('SolarWindows.inl')
def fn(src,sig):
    i=src.index(sig); j=src.index('{',i); depth=0; k=j
    while True:
        c=src[k]
        if c=='{': depth+=1
        elif c=='}':
            depth-=1
            if depth==0: break
        k+=1
    return src[i:k+1]
out=[]
i=ext.index('struct FExterior'); j=ext.index('};\n',ext.index('int Trim('))+3
out.append(ext[i:j]); out.append(win)
for sig in ['void FurnishOpening(','void MasonryPlinth(','void EntranceBoards(','void FinishJoinery(']: out.append('    '+fn(joi,sig))
import re
out.append('    '+re.search(r'double PartyGap=[^;]*;',art).group(0))
for sig in ['void Door(double X','void SideRooms(','void Gable(const solar::Home& H']: out.append('    '+fn(art,sig))
cp=fn(art,'void ClayPan('); cp=cp[:cp.index('if(Key<0)return;')]+'}\n'; out.append('    '+cp)
txt='\n'.join(out)
for sig,lab in [('void Window(','window'),('void WallReturns(','wall'),('void RoofWindows(','roofwin'),('void FurnishOpening(','furnish'),('void MasonryPlinth(','plinth'),('void EntranceBoards(','boards'),('void Door(','door'),('void Gable(','gable'),('void ClayPan(','tile')]:
    i=txt.index(sig); j=txt.index('{',i); txt=txt[:j+1]+' Scope _scope(*this,"%s");'%lab+txt[j+1:]
open(os.path.join(OUT,'body.inl'),'w').write(txt)
c=art[art.index('constexpr int Alloy='):art.index('FVector P(solar::V A)')]
open(os.path.join(OUT,'colours.inl'),'w').write(c)
