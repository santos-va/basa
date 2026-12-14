"""Install an official, already licensed Epic Linux zip locally. Never downloads or accepts terms."""
from argparse import ArgumentParser
import json
from pathlib import Path, PurePosixPath
import os
import shutil
import stat
import subprocess
import tempfile
import zipfile


def install(archive, target):
    if target.exists() or target.is_symlink():
        raise ValueError(f'Choose a new directory. Already exists: {target}')
    target.parent.mkdir(parents=True,exist_ok=True)
    suffix='Engine/Build/Build.version'
    editor='Engine/Binaries/Linux/UnrealEditor'
    build='Engine/Build/BatchFiles/Linux/Build.sh'
    with zipfile.ZipFile(archive) as z:
        entries=z.infolist()
        names=set(z.namelist())
        configs=[n for n in names if n==suffix or n.endswith('/'+suffix)]
        if len(configs)!=1:
            raise ValueError('Expected one Unreal Engine installation')
        config=configs[0]
        prefix=config[:-len(suffix)]
        if any(prefix+key not in names for key in [editor,build]):
            raise ValueError('Missing UnrealEditor or Build.sh for Linux')
        for entry in entries:
            path=PurePosixPath(entry.filename)
            if path.is_absolute() or '..' in path.parts or '\\' in entry.filename:
                raise ValueError('Invalid path in archive')
            if stat.S_ISLNK(entry.external_attr>>16):
                link=PurePosixPath(z.read(entry).decode())
                resolved=PurePosixPath(os.path.normpath(str(path.parent/link)))
                if link.is_absolute() or '..' in resolved.parts or not resolved.is_relative_to(PurePosixPath(prefix)):
                    raise ValueError('Archive link points outside engine')
        version=json.loads(z.read(config))
        project=Path(__file__).resolve().parents[2]/'Basa.uproject'
        expected=json.loads(project.read_text())['EngineAssociation']
        if f"{version['MajorVersion']}.{version['MinorVersion']}"!=expected:
            raise ValueError(f'Basa.uproject targets UE {expected}.x')
        size=sum(e.file_size for e in entries)
        free=shutil.disk_usage(target.parent).free
        if size>free:
            raise ValueError(f'Archive requires {size/2**30:.1f} GiB, only {free/2**30:.1f} GiB available')
    with tempfile.TemporaryDirectory(dir=target.parent,prefix='.basa-ue-') as tmp:
        stage=Path(tmp)/'unpacked'
        subprocess.run(['unzip','-qn',str(archive.resolve()),'-d',str(stage)],check=True)
        root=stage/prefix
        if not (root/editor).is_file() or not (root/build).is_file():
            raise ValueError('Incomplete installation')
        (root/editor).chmod((root/editor).stat().st_mode|stat.S_IXUSR)
        if target.exists() or target.is_symlink():
            raise FileExistsError(target)
        root.rename(target)
    return target


if __name__=='__main__':
    parser=ArgumentParser(description=__doc__)
    parser.add_argument('archive',type=Path)
    parser.add_argument('target',type=Path)
    args=parser.parse_args()
    print(install(args.archive,args.target.absolute()))
