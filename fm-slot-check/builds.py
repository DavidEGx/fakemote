from pathlib import Path
import hashlib, zipfile
base=Path(__file__).resolve().parent
with (base/'builds.h').open('w') as f:
    for suffix,label in [('253-profiles-ab','Auto Profiles AB (2CB)'),('251-profiles','Auto Profiles (2CA)'),('251-sticks','Sideways L3+R3'),('251','Sideways LB+L3'),('252','Original Classic LB+L3'),('253','Pointer LB+L3 (2CP)')]:
        with zipfile.ZipFile(base.parent/f'fakemote-2c-wii-{suffix}.zip') as z:
            name,=[n for n in z.namelist() if n.endswith('/FAKEMOTE.app')]
            raw=z.read(name)
            for data in dict.fromkeys([raw,raw+b'\0'*(-len(raw)%32)]):
                digest=','.join(f'0x{x:02x}' for x in hashlib.sha1(data).digest())
                print('    {"%s",%d,{%s}},'%(label,len(data),digest),file=f)
