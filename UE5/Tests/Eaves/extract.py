# Collects the house code of the scene painter so that it can run outside the
# engine: walls, joinery, roof, eaves, gutters, downpipes, dormers, chimneys.
# Every drawing call is prefixed with the source file and line it came from.
import os,re,sys
S=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','Source','Solarwerk','')
OUT=sys.argv[1] if len(sys.argv)>1 else '.'
FILES=['SolarArt.cpp','SolarNature.inl','SolarExterior.inl','SolarWindows.inl','SolarJoinery.inl','SolarEnvironmentArt.inl']
def read(n): return open(S+n,encoding='utf-8-sig').read().replace('\r\n','\n')
SRC={n:read(n) for n in FILES}
CALL=re.compile(r'(?<![\w.>])(Part|Box|Beam|Ellipsoid|Strip|Rail)\(')
def tag(text,name,first,plain=False):
    """Prefix each drawing call with From(file,line). `first` is the 1-based line of text[0]."""
    fid=FILES.index(name); out=[]
    # A local lambda of the same name is not the painter's own call.
    local=set(re.findall(r'auto (Part|Box|Beam|Ellipsoid|Strip|Rail)=\[',text))
    for k,line in enumerate(text.split('\n')):
        code=line.split('//')[0]
        if not plain and not re.match(r'\s*void (Part|Box|Beam|Ellipsoid|Strip|Rail)\(',code):
            line=CALL.sub(lambda m:m.group(0) if m.group(1) in local else 'From(%d,%d).%s('%(fid,first+k,m.group(1)),code)+line[len(code):]
        out.append(line)
    return '\n'.join(out)
def span(src,sig,start=0):
    i=src.index(sig,start); j=src.index('{',i); depth=0; k=j
    while True:
        c=src[k]
        if c=='{': depth+=1
        elif c=='}':
            depth-=1
            if depth==0: break
        k+=1
    return i,k+1
def fn(name,sig,plain=False,cut=None,scope=None):
    src=SRC[name]; i,k=span(src,sig); text=src[i:k]
    if cut: text=text[:text.index(cut)]+'}\n'
    first=src.count('\n',0,i)+1
    text=tag(text,name,first,plain)
    if scope:
        j=text.index('{'); text=text[:j+1]+' Scope _scope(*this,"%s");'%scope+text[j+1:]
    return '    '+text
out=[]
ext=SRC['SolarExterior.inl']
i=ext.index('struct FExterior'); j=ext.index('};\n',ext.index('int Trim('))+3
out.append(ext[i:j])
out.append(fn('SolarExterior.inl','void ExteriorDetails(',scope='finish'))
win=SRC['SolarWindows.inl']
out.append(tag(win,'SolarWindows.inl',1))
for sig,scope in [('void FurnishOpening(','furnish'),('void MasonryPlinth(','plinth'),('void EntranceBoards(','boards'),('void FinishJoinery(',None)]:
    out.append(fn('SolarJoinery.inl',sig,scope=scope))
out.append('    '+re.search(r'double PartyGap=[^;]*;',SRC['SolarArt.cpp']).group(0))
out.append(fn('SolarArt.cpp','void Rail(FVector A',plain=True))
out.append(fn('SolarArt.cpp','void Strip(FVector A',plain=True))
for sig,scope,cut in [('void Door(double X','door',None),('void SideRooms(',None,None),('void ClayPan(','tile','if(Key<0)return;'),
                      ('void Gable(const solar::Home& H','roof',None),('void House(double X','house',None),
                      ('void RoofDetail(','rooftop',None),('void ApartmentBalcony(','balcony',None),('void Setting(const solar::Build& B)','setting',None)]:
    out.append(fn('SolarArt.cpp',sig,scope=scope,cut=cut))
out.append(fn('SolarNature.inl','void LaneDormer(',scope='dormer'))
# The roof fittings of the neighbours are a local lambda. Lift it out as a member.
nat=SRC['SolarNature.inl']
i,k=span(nat,'auto RoofFittings=[&]')
text=nat[i:k]; first=nat.count('\n',0,i)+1
text=tag(text,'SolarNature.inl',first)
text=text.replace('auto RoofFittings=[&](double X,double Y,double S,int Floors,int Wall,int Style)',
                  'void RoofFittings(double X,double Y,double S,int Floors,int Wall,int Style)',1)
j=text.index('{'); text=text[:j+1]+' using namespace solarpaint; Scope _scope(*this,"fitting");'+text[j+1:]
out.append('    '+text)
txt='\n'.join(out)
for sig,lab in [('void Window(','window'),('void WallReturns(','wall'),('void RoofWindows(','roofwin')]:
    i=txt.index(sig); j=txt.index('{',i); txt=txt[:j+1]+' Scope _scope(*this,"%s");'%lab+txt[j+1:]
open(os.path.join(OUT,'body.inl'),'w').write(txt)
art=SRC['SolarArt.cpp']
open(os.path.join(OUT,'colours.inl'),'w').write(art[art.index('constexpr int Alloy='):art.index('FVector P(solar::V A)')])
with open(os.path.join(OUT,'files.inl'),'w') as f:
    f.write('static const char* const SourceFiles[]={'+','.join('"%s"'%n for n in FILES)+'};\n')
# Lines of the roof cover: tiles, courses and rolls overlap each other by design.
gab=SRC['SolarArt.cpp']; i,k=span(gab,'void Gable(const solar::Home& H')
a=gab.index('if(Close)',i); b=gab.index('for(double End:{-1.,1.})',a)
la=gab.count('\n',0,a)+1; lb=gab.count('\n',0,b)+1
ci,ck=span(gab,'void ClayPan(')
with open(os.path.join(OUT,'cover.txt'),'w') as f:
    for l in range(la,lb): f.write('0 %d\n'%l)
    for l in range(gab.count('\n',0,ci)+1,gab.count('\n',0,ck)+2): f.write('0 %d\n'%l)
