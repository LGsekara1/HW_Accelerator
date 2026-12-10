"""Prepare a qualified local SAD2 Cypress image; never touches a board or publishes binaries."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess
import sys
import tempfile
# Windows launchers may inherit PYTHONSAFEPATH; import only from our own checkout.
sys.path.insert(0, str(Path(__file__).resolve().parent))
from sad_profile import load_profile
from terasic_pcd import pcd

ROOT=Path(__file__).resolve().parents[1]
CACHE=ROOT/'build/sad02-images'
REG=ROOT/'config/sad_profiles.json'

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def fingerprint(profile):
    h=hashlib.sha256(json.dumps(profile,sort_keys=True).encode())
    for folder, suffixes in [('rtl',{'.sv'}),('hardware/de2_native',{'.py','.sh','.sv','.tcl','.qsf','.qpf'}),('hardware/de2_usb',{'.sv','.tcl','.sdc','.py'}),('hardware/platform',{'.sv','.tcl'}),('software',{'.h','.c','.S','.ld','.py'}),('scripts',set())]:
        for p in sorted((ROOT/folder).rglob('*')):
            if not p.is_file() or p.suffix not in suffixes and p.name not in ('sad_profile.py','terasic_pcd.py','prepare_sad02.py'):continue
            if any(s in ('build','out','__pycache__') for s in p.relative_to(ROOT/folder).parts):continue
            h.update(p.relative_to(ROOT).as_posix().encode()+b'\0');h.update(p.read_bytes().replace(b'\r\n',b'\n')+b'\0')
    return h.hexdigest()

def slacks(text):
    rows=re.findall(r'^Type\s*:\s*([^\r\n]+)\s*\nSlack\s*:\s*([+-]?[\d.]+)\s*$',text,re.M)
    if not rows or not all(any(s in label for label,_ in rows) for s in ('Setup','Hold','sdr_pin')):
        raise ValueError('missing setup, hold or SDRAM clock in STA summary')
    vals={label:float(v) for label,v in rows}
    if any(v<0 for v in vals.values()): raise ValueError(f'negative constrained timing slack: {min(vals.values()):.3f} ns; not eligible for programming')
    return {s:min(v for k,v in vals.items() if s in k) for s in ('Setup','Hold')}

def assembled(asm,sof):
    if re.search(r'Warning \(115003\)|Unlicensed IP:',asm,re.I):
        raise ValueError('Quartus refused to generate a programming file (unlicensed IP). Configure the Nios V/m IP license in Quartus on this host; no board image was approved.')
    if not re.search(r'Assembler was successful',asm,re.I) or not sof.is_file() or sof.stat().st_size<1024:
        raise ValueError('no successful assembled image')

def qualify(build,name,profile,dest,fp):
    build=build.resolve(); snapshot=build/'sad_profiles.json'; out=build/'output_files'
    if load_profile(name,snapshot)!=profile:raise ValueError('selected source profile differs from build snapshot')
    runpy.run_path(str(ROOT/'hardware/de2_native/check_map.py'))['check'](build/'native_system.sopcinfo',True,snapshot,name)
    elf=build/'native-batch.elf'; image=build/'native_system/synthesis/submodules/native_system_ram.hex'
    n=runpy.run_path(str(ROOT/'hardware/de2_usb/check_firmware.py'))['check'](elf,image,57344)
    if image.read_bytes()!=(build/'native_system_ram.hex').read_bytes():raise ValueError('inconsistent reset images')
    fit=(out/'de2_native.fit.summary').read_text(errors='replace')
    if not re.search(r'Fitter Status\s*:\s*Successful',fit,re.I) or 'EP4CE115F29C7' not in fit:raise ValueError('fit did not succeed for DE2-115')
    timing=slacks((out/'de2_native.sta.summary').read_text(errors='replace'))
    asm=(build/'asm.log').read_text(errors='replace'); sof=out/'de2_native.sof'
    assembled(asm,sof)
    dest.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        pack=Path(tmp)/'new';pack.mkdir();shutil.copyfile(sof,pack/'image.sof');shutil.copyfile(snapshot,pack/'sad_profiles.json')
        report=dict(profile=name,source_fingerprint=fp,firmware_sha256=sha(elf),reset_bytes=n,constrained_slack_ns=timing,board_tested=False)
        (pack/'build.json').write_text(json.dumps(report,indent=2)+'\n'); (pack/'sha256.json').write_text(json.dumps({p.name:sha(p) for p in sorted(pack.iterdir())},indent=2)+'\n');pack.rename(dest)
    return dest

def ensure(name,build=None):
    if not re.fullmatch('sad2-[a-z0-9-]+',name):raise ValueError('select a sad2-* profile')
    cfg=Path(os.environ.get('SAD_PROFILES') or REG).resolve();p=load_profile(name,cfg);fp=fingerprint(p);dest=CACHE/name/fp
    if dest.exists():
        hashes=json.loads((dest/'sha256.json').read_text()); meta=json.loads((dest/'build.json').read_text())
        if set(hashes)!={'image.sof','sad_profiles.json','build.json'} or any(sha(dest/k)!=v for k,v in hashes.items()) or meta['source_fingerprint']!=fp or meta['profile']!=name or load_profile(name,dest/'sad_profiles.json')!=p: raise ValueError('invalid cache; move it aside before rebuilding')
        return dest
    if build is None:
        q=Path(os.environ.get('QUARTUS_ROOTDIR') or 'C:/intelFPGA_lite/22.1std/quartus').resolve()
        if not (q/'bin64/quartus_fit.exe').is_file():raise ValueError('first build needs Quartus Lite 22.1std, Cyclone IV and licensed Nios V; set QUARTUS_ROOTDIR')
        git=Path(shutil.which('git') or ''); bash=Path(os.environ.get('GIT_BASH') or next((str(p) for p in [git.parent.parent/'bin/bash.exe',git.parent.parent.parent/'bin/bash.exe',Path('C:/Program Files/Git/bin/bash.exe')] if p.is_file()),''))
        if not bash.is_file():raise ValueError('install Git for Windows or set GIT_BASH to its bash.exe')
        vendor=pcd(ROOT/'build/vendor');env=dict(os.environ,QUARTUS_ROOTDIR=q.as_posix(),CYPRESS_PCD=vendor.as_posix(),SAD_PROFILE=name,NATIVE_USB_CONTROLLER='cypress',SAD_PROFILES=cfg.as_posix());env['PATH']=str(Path(sys.executable).parent)+os.pathsep+env['PATH']
        with subprocess.Popen([str(bash),'hardware/de2_native/build.sh','--compile'],cwd=ROOT,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,errors='replace') as proc:
            for line in proc.stdout:
                print(line,end='',flush=True);candidate=line.strip()
                if len(candidate)<512 and re.fullmatch(r'[A-Za-z]:[/\\].*[/\\](?:cypress|'+re.escape(name)+r')-[A-Za-z0-9]+',candidate):build=Path(candidate)
            if proc.wait()!=0:raise ValueError(f'Quartus/firmware build failed for {name}; no image approved')
        if build is None:raise ValueError('build directory missing from output')
    return qualify(build,name,p,dest,fp)

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('name');ap.add_argument('--from-build',type=Path,help='qualify the just-completed build of this exact source (maintainer only)');ap.add_argument('--destination',type=Path,help='write the qualified image directory name here');a=ap.parse_args()
    try:
        dest=ensure(a.name,a.from_build);print('Qualified local image directory:',dest)
        if a.destination:a.destination.write_text(str(dest),encoding='utf8')
    except (ValueError,OSError,KeyError) as e:sys.exit(str(e))
