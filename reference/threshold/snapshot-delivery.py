"""Create a checked snapshot of the sealed production code and editorial notes."""
from pathlib import Path
import hashlib, io, json, tarfile
from datetime import datetime, timezone
base=Path("reference/threshold")
tar=base/"scene31.tar.gz"
manifest=json.loads((base/"delivery-manifest.json").read_text())['sha256']
def digest(data):return hashlib.sha256(data).hexdigest()
paths=sorted(p for top in ('production','edit') for p in Path(top).rglob('*')
             if p.is_file() and not p.is_symlink() and '__pycache__' not in p.parts and 'build' not in p.parts and not p.name.startswith('.') and p.suffix not in ('.pyc','.o'))
files={str(p):p.read_bytes() for p in paths}
for name,value in manifest.items():
    if name.startswith('production/'):assert digest(files[name])==value,name
if not tar.exists():
    with tarfile.open(tar,'x:gz',compresslevel=9) as archive:
        for n,blob in files.items():
            meta=archive.gettarinfo(n)
            meta.uid=meta.gid=0
            meta.uname=meta.gname=""
            assert meta.isfile() and len(blob)==meta.size
            archive.addfile(meta,io.BytesIO(blob))
with tarfile.open(tar,'r:gz') as archive:
    assert list(files)==archive.getnames()
    for member in archive:
        assert member.isfile()
        assert digest(archive.extractfile(member).read())==digest(files[member.name])
(base/'scene31.sha256').write_text(''.join(f'{digest(b)}  {p}\n' for p,b in files.items()))
print(len(files),'verified files,',sum(p.startswith("production/") for p in manifest),'sealed scene sources.')
print(digest(tar.read_bytes()),tar)
