"""Read-only check for embedded Windows profile roots or private build folders.
Run with a Windows staging directory or single executable. JSON is written to
stdout. Exit code 2 means a match, 1 means an incomplete check. No local
usernames or matching text are copied into the report.
"""
from pathlib import Path
import argparse,hashlib,json

def scan(path):
    markers={name+'/'+enc:token.encode(enc) for name,token in (
        ('windows-user',':/users/'),('escaped-user','://users//'),
        ('build-dir','solarwerkruntime'),('qa-dir','orbit34-shipping')
        ) for enc in ('utf-8','utf-16le')}
    root=path if path.is_dir() else path.parent
    files=sorted(p for p in path.rglob('*') if p.is_file()) if path.is_dir() else [path]
    if not files:raise ValueError('Empty directory')
    findings=[]
    total=0
    hashes={}
    overlap=max(map(len,markers.values()))-1
    for target in files:
        name=target.relative_to(root).as_posix()
        digest=hashlib.sha256()
        start=0
        prev=b''
        with target.open('rb') as f:
            while chunk:=f.read(4*1024*1024):
                digest.update(chunk)
                buf=prev+chunk.lower().replace(b'\\',b'/')
                for label,needle in markers.items():
                    i=max(0,len(prev)+1-len(needle))
                    while (i:=buf.find(needle,i))>=0:
                        findings.append(dict(file=name,kind=label,offset=start-len(prev)+i))
                        i+=len(needle)
                start+=len(chunk)
                prev=buf[-overlap:]
        total+=start
        if target.suffix.lower()=='.exe':
            hashes[name]=digest.hexdigest().upper()
    return dict(pass_check=not findings,files=len(files),bytes=total,executables=hashes,findings=findings)
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('target',type=Path)
    result=scan(parser.parse_args().target.resolve(strict=True))
    print(json.dumps(result,indent=2))
    raise SystemExit(0 if result['pass_check'] else 2)
