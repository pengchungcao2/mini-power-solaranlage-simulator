"""Build the opt-in Win64 preview without editing any game source or public binary.

Run from a VS 2022 x64 developer prompt after the normal Development build.
Use the same compiler, SDK and Unreal Engine installation as that build.
"""
import argparse
import csv
from pathlib import Path
import re
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[1]
VERSION = (PROJECT / 'VERSION').read_text('utf-8').strip()


def fields(out):
    rows = []
    for line in (PROJECT / 'UE5/Source/Solarwerk/SolarLookFields.inl').read_text('utf-8-sig').splitlines():
        if not line.startswith('TUNE('):
            continue
        key, label, unit, lo, hi, step, neutral, default = next(csv.reader([line[5:-1]]))
        assert re.fullmatch('[A-Za-z][A-Za-z0-9_]*', key)
        assert not any(c in label + unit for c in ('"', '\\'))
        assert float(lo) <= float(default) <= float(hi) and float(step) > 0
        for num in (default, hi):
            index = (float(num) - float(lo)) / float(step)
            assert abs(index - round(index)) < 1e-4, key
        rows.append(f'new Field{{Key="{key}",Label="{label}",Unit="{unit}",Min={lo}f,Max={hi}f,Step={step}f,Default={default}f}}')
    assert 0 < len(rows) <= 128 and re.fullmatch(r'\d+\.\d{3}', VERSION)
    (out / 'Fields.cs').write_text('namespace MiniPower { static class Fields {\n'
        f'public const string Version="{VERSION}";\n'
        'public static readonly Field[] All={\n' + ',\n'.join(rows)+'\n};}}\n', 'utf-8-sig')
    print(f'{len(rows)} fields in {VERSION}')


def companion(out):
    fields(out)
    subprocess.run(['csc.exe', '/nologo', '/platform:x64', '/codepage:65001', '/target:winexe',
        '/optimize+', '/out:Mini-Power-Director.exe', '/r:System.Windows.Forms.dll',
        '/r:System.Drawing.dll', '/r:System.Web.Extensions.dll', '/r:System.Core.dll',
        HERE/'Program.cs', HERE/'DirectorPanel.cs', 'Fields.cs'], cwd=out, check=True)


def runtime(out, build, engine):
    source_dir = build / 'Source/Solarwerk'
    current = (PROJECT/'UE5/Source/Solarwerk/SolarRuntime.cpp').read_text('utf-8-sig')
    assert current == (source_dir/'SolarRuntime.cpp').read_text('utf-8-sig'), 'Refresh regular build first'
    for name in ['SolarDirector.inl','SolarTuning.inl']:
        shutil.copyfile(HERE / name, out / name)
    changes = [
        ('const solarlook::FProfile solarlook::Scene{};', 'const solarlook::FProfile solarlook::Scene=solarlook::FProfile::Reference();'),
        ('#include "SolarPhoneInput.inl"', '#include "SolarPhoneInput.inl"\n#include "SolarDirector.inl"'),
        ('    Super::Tick(DeltaSeconds);', '''    Super::Tick(DeltaSeconds);
    Live::Sync();
    Live::BeforeFrame(*this);
    ON_SCOPE_EXIT { Live::Scene(*this,Yard.Get(),Installed.Get(),Moving.Get(),DetailView.Get()); };
    if(Live::Frozen) return;'''),
    ]
    for method, code in [('CalcCamera(float,FMinimalViewInfo& OutResult)', 'ON_SCOPE_EXIT { Live::Lens(*this,OutResult); };'),
                         ('EndPlay(const EEndPlayReason::Type Reason)', 'Live::Restore(); Live::CloseLink();')]:
        line = 'void ASolarPawn::'+method+'\n{'
        changes.append((line, line+'\n    '+code))
    for before, after in changes:
        assert current.count(before) == 1, before
        current = current.replace(before, after)
    (out/'SolarRuntime.cpp').write_text(current,'utf-8-sig')
    inter = build / 'Intermediate/Build/Win64/x64'
    module = inter / 'UnrealGame/Development/Solarwerk'
    cc = (module/'SolarRuntime.cpp.obj.rsp').read_text('utf-8-sig')
    ld = (inter/'Solarwerk/Development/Solarwerk.exe.rsp').read_text('utf-8-sig')
    for origin in [module,source_dir]:
        cc = cc.replace(origin.as_posix()+'/SolarRuntime.cpp',out.as_posix()+'/SolarRuntime.cpp')
    cc += '\n/I "'+source_dir.as_posix()+'"\n'
    ld = ld.replace((module/'SolarRuntime.cpp.obj').as_posix(),(out/'SolarRuntime.cpp.obj').as_posix())
    ld = ld.replace((build/'Binaries/Win64/Solarwerk.').as_posix(),(out/'Solarwerk.').as_posix())
    assert f'/Fo"{out.as_posix()}/SolarRuntime.cpp.obj"' in cc
    assert f'/OUT:"{out.as_posix()}/Solarwerk.exe"' in ld and f'/PDB:"{out.as_posix()}/Solarwerk.pdb"' in ld
    assert ld.count((out/'SolarRuntime.cpp.obj').as_posix())==1
    for cmd, data in [('cl.exe',cc),('link.exe',ld)]:
        path = out/(cmd+'.rsp')
        path.write_text(data,'utf-8-sig')
        subprocess.run([cmd,'@'+str(path)],cwd=engine/'Engine/Source',check=True)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('part',choices=['companion','runtime','fields'])
    ap.add_argument('out',type=Path)
    ap.add_argument('--build',type=Path)
    ap.add_argument('--engine',type=Path)
    args=ap.parse_args()
    target=args.out.resolve()
    target.mkdir(exist_ok=True,parents=True)
    if args.part == 'runtime':
        assert args.build and args.engine
        assert not target.is_relative_to(args.build.resolve()) and not target.is_relative_to(PROJECT/'UE5')
        runtime(target,args.build.resolve(),args.engine.resolve())
    elif args.part == 'fields':
        fields(target)
    else:
        companion(target)
