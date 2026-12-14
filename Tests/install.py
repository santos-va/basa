"""Installer checks with inert files, independent of Epic binaries."""
from pathlib import Path
from tempfile import TemporaryDirectory
import zipfile
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools/unreal'))
from install import install

with TemporaryDirectory() as tmp:
    root=Path(tmp)
    for i,(prefix,bad) in enumerate([('',''),('Linux/',''),('','../escape'),('','/bad')]):
        archive=root/'test.zip'
        with zipfile.ZipFile(archive,'w') as z:
            z.writestr(prefix+'Engine/Build/Build.version','{"MajorVersion":5,"MinorVersion":8}')
            z.writestr(prefix+'Engine/Binaries/Linux/UnrealEditor',b'fixture only')
            z.writestr(prefix+'Engine/Build/BatchFiles/Linux/Build.sh',b'fixture only')
            if bad:z.writestr(bad,'bad')
        target=root/str(i)
        if bad:
            try:install(archive,target)
            except ValueError:pass
            else:raise AssertionError(bad)
            assert not target.exists()
        else:
            install(archive,target)
            assert (target/'Engine/Binaries/Linux/UnrealEditor').read_bytes()==b'fixture only'
            try:install(archive,target)
            except ValueError:pass
            else:raise AssertionError('would overwrite destination')
    print('PASS: archive layout, root prefix, invalid paths, existing destination')
