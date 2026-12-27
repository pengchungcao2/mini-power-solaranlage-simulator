"""Build an isolated UE 5.9 Win64 Shipping candidate from existing local UBT outputs.
Uses the original MSVC response files as inputs only. No engine, game or release
files are modified. Run with Python 3.11+ after a successful local UBT build.
"""
import argparse, csv, hashlib, json, os, re, subprocess
from pathlib import Path

def sha(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest().upper()

def require(ok, msg):
    if not ok: raise RuntimeError(msg)

def write(path, text):
    path.write_text(text, encoding='utf-8')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('qa',type=Path,help='Local Orbit34-Shipping QA root')
    parser.add_argument('name',help='New isolated working directory under QA/Work')
    parser.add_argument('--engine',type=Path,default=Path.home()/'Epic Games'/'UE_5.9'/'Engine')
    args=parser.parse_args()
    require(re.fullmatch(r'[A-Za-z0-9_-]+',args.name),'Invalid build name')
    qa=args.qa.resolve(strict=True)
    engine=args.engine.resolve(strict=True)
    project=qa/'Solarwerk'
    folder=project/'Intermediate/Build/Win64/x64/Solarwerk/Shipping'
    exe='Solarwerk-Win64-Shipping.exe'
    bin_dir=project/'Binaries/Win64'
    receipt=json.loads((bin_dir/'Solarwerk-Win64-Shipping.target').read_text(encoding='utf-8-sig'))
    require(receipt['Configuration']=='Shipping' and receipt['TargetName']=='Solarwerk' and receipt['Platform']=='Win64' and receipt['Version']['Changelist']==61469031,'Wrong UE build')
    compiler=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/14.44.35207/bin/Hostx64/x64'
    require((compiler/'cl.exe').is_file() and (compiler/'link.exe').is_file(),'Check original MSVC toolchain')
    base=bin_dir/exe
    base_sha=sha(base)
    with (qa/'Logs/Windows.csv').open(encoding='utf-8-sig') as f: manifest=list(csv.DictReader(f))
    require(any(i['Path'].replace('\\','/')=='Solarwerk/Binaries/Win64/'+exe and i['SHA256']==base_sha for i in manifest),'Source EXE mismatch')
    work=qa/'Work'/args.name
    require(work.resolve().is_relative_to(qa) and not work.exists(),'Select an unused isolated QA directory')
    work.mkdir(parents=True)
    out=work/'Objects'
    out.mkdir()
    logs=work/'Logs'
    logs.mkdir()
    sdk=Path(os.environ['ProgramFiles(x86)'])/'Windows Kits/10/bin/10.0.22621.0/x64'
    require((sdk/'mt.exe').is_file(),'Check original Windows SDK')
    env=dict(os.environ,TMP=str(out),TEMP=str(out))
    env['PATH']=os.pathsep.join([str(compiler),str(sdk),env['PATH']])
    for k in ('CL','_CL_','LINK','_LINK_'):
        require(not env.get(k),f'Unexpected {k} options')
    def execute(tool,rsp,stem):
        with (logs/(stem+'.txt')).open('wb') as log:
            code=subprocess.run([str(compiler/tool),'@'+str(rsp)],cwd=engine/'Source',env=env,stdout=log,stderr=subprocess.STDOUT).returncode
        if code:
            print((logs/(stem+'.txt')).read_text(encoding='cp1252',errors='replace')[-2400:])
            raise RuntimeError(f'{tool} {stem} failed {code}')
        print(stem,'OK',flush=True)
    build_defs=(folder/'BuildSettings/Definitions.h').read_text(encoding='utf-8-sig')
    for key in ('BUILD_USER','BUILD_USERDOMAINNAME','BUILD_MACHINENAME'):
        require(f'#define {key} ""' in build_defs,'Private build metadata present')
    old=re.search(r'^#define UE_VFS_PATHS "(.*)"$' ,build_defs,flags=re.M)
    require(old is not None,'Missing VFS mapping')
    fields=old.group(1).split(';')
    require(fields[0]==r'Z:\\UEVFS\\Root' and fields[1]==str(engine.parent).replace('\\','\\\\') and fields[-1]=='','Unexpected VFS mapping')
    # Preserve the SDK/compiler mappings. The first pair only maps UE source
    # paths back to the build machine in stack traces and trace diagnostics.
    header=out/'ShippingSourcePaths.h'
    write(header,'#ifndef UE_VFS_PATHS\n#error BuildSettings definition missing\n#endif\n#undef UE_VFS_PATHS\n#define UE_VFS_PATHS "'+';'.join(fields[2:])+'"\n')
    lnk=(folder/(exe+'.rsp')).read_text(encoding='utf-8-sig')
    for module in ('BuildSettings','Projects'):
        name='Module.'+module+'.cpp'
        source=folder/module
        shared=(source/(module+'.Shared.rsp')).read_text(encoding='utf-8-sig').splitlines()
        require(shared.count('/FC')==1 and '/Z7' in shared,'Unexpected /FC settings')
        if module=='Projects':
            shared.remove('/FC')
        orig=(source/(name+'.obj.rsp')).read_text(encoding='utf-8-sig').splitlines()
        rsp=[]
        for line in orig:
            if line.startswith('@'):
                require(line=='@"'+(source/(module+'.Shared.rsp')).as_posix()+'"','Unexpected response file')
                rsp.extend(shared)
            elif line.startswith(('/Fo','/experimental:log ','/sourceDependencies ')):
                rsp.append(line.replace(source.as_posix()+'/',out.as_posix()+'/'))
            else: rsp.append(line)
        if module=='BuildSettings':
            rsp.append('/FI"'+header.as_posix()+'"')
        if module=='Projects':
            # Generate a private unity compilation unit, with the original
            # PluginManager source verbatim and the original source line numbers.
            # Only the compiler-reported path becomes relative. No changes are
            # made to the engine checkout or the UBT unity source.
            plugin='Runtime/Projects/Private/PluginManager.cpp'
            unity=(source/name).read_text(encoding='utf-8-sig')
            inc=f'#include "{plugin}"'
            require(unity.count(inc)==1,'PluginManager unity layout changed')
            first=unity[:unity.index(inc)].count('\n')+1
            body=(engine/'Source'/plugin).read_text(encoding='utf-8-sig')
            generated=f'#line 1 "{plugin}"\n'+body+f'\n#line {first+1} "{name}"'
            write(out/name,unity.replace(inc,generated))
            require(rsp[0]=='"'+(source/name).as_posix()+'"','Unexpected unity input')
            rsp[0]='"'+(out/name).as_posix()+'"'
        obj=out/(name+'.obj')
        require('/Fo"'+obj.as_posix()+'"' in rsp,'Unsafe object output')
        for line in rsp:
            if line.startswith(('/Fo','/experimental:log ','/sourceDependencies ')):
                require(out.as_posix()+'/' in line,'Unsafe auxiliary output path')
        cl_rsp=out/(name+'.rsp')
        write(cl_rsp,'\n'.join(rsp)+'\n')
        execute('cl.exe',cl_rsp,module)
        old_obj='"'+(source/obj.name).as_posix()+'"'
        require(lnk.count(old_obj)==1,'Unknown object list')
        lnk=lnk.replace(old_obj,'"'+obj.as_posix()+'"')
    for op,extension in (('OUT','exe'),('PDB','pdb')):
        fname=Path(exe).with_suffix('.'+extension).name
        old='/'+op+':"'+(bin_dir/fname).as_posix()+'"'
        require(lnk.count(old)==1,'Unknown linker output')
        lnk=lnk.replace(old,'/'+op+':"'+(out/fname).as_posix()+'"')
    require(not re.search(r'^/(?:IMPLIB|MAP|PDBSTRIPPED|ILK|LINKREPRO|MANIFESTFILE):',lnk,re.I|re.M),'Check extra linker outputs')
    lnk+='\n/CGTHREADS:1\n'
    lr=out/'Link.rsp'
    write(lr,lnk)
    execute('link.exe',lr,'Link')
    require(sha(base)==base_sha,'Original changed during link')
    report={'inputs':{key:sha(path) for key,path in {
            'project_receipt':bin_dir/'Solarwerk-Win64-Shipping.target',
            'link_response':folder/(exe+'.rsp'),
            'buildsettings_definitions':folder/'BuildSettings/Definitions.h',
            'plugin_manager':engine/'Source'/plugin,
            'projects_unity':folder/'Projects/Module.Projects.cpp',
            'build_settings_object':out/'Module.BuildSettings.cpp.obj',
            'projects_object':out/'Module.Projects.cpp.obj',
            'build_script':Path(__file__)}.items()},
            'source_sha256':base_sha,'candidate_sha256':sha(out/exe),'bytes':(out/exe).stat().st_size,
            'modules':['BuildSettings','Projects'],'ue_cl':61469031,'compiler':compiler.parents[2].name,
            'change':'Removed local engine VFS stack-trace root and used relative PluginManager diagnostic path.'}
    write(logs/'Build.json',json.dumps(report,indent=2))
    print(report)
if __name__=='__main__':main()
