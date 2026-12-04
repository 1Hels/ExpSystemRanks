#!/usr/bin/env python3
"""Restore exact UE4SS release sources from the existing repository. No Git writes."""
import argparse, base64, hashlib, json, pathlib, subprocess, urllib.request, os
here=pathlib.Path(__file__).resolve().parent
m=json.loads((here/'SOURCE_REFS.json').read_text(encoding='utf-8'))
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--repo',type=pathlib.Path,default=here,help='Path to existing local Git checkout')
p.add_argument('--online',action='store_true',help='Allow public GitHub blob API fallback')
a=p.parse_args()
def blob_id(b):return hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()
failed=[]
for f in m['files']:
    name=f['name']; expected=f['git_blob_sha1']; dest=here/name
    if dest.exists() and blob_id(dest.read_bytes())==expected:continue
    old=a.repo/m['original_directory']/name
    b=old.read_bytes() if old.is_file() else None
    if b is None or blob_id(b)!=expected:
        try:b=subprocess.check_output(['git','-C',str(a.repo),'cat-file','blob',expected],stderr=subprocess.DEVNULL)
        except (OSError,subprocess.CalledProcessError):b=None
    if (b is None or blob_id(b)!=expected) and a.online:
        try:
            u='https://api.github.com/repos/'+m['repository']+'/git/blobs/'+expected
            req=urllib.request.Request(u,headers={'Accept':'application/vnd.github+json','User-Agent':'ESR-source-restore'})
            token=os.environ.get('GH_TOKEN') or os.environ.get('GITHUB_TOKEN')
            if token: req.add_header('Authorization','Bearer '+token)
            with urllib.request.urlopen(req,timeout=30) as r:d=json.load(r)
            b=base64.b64decode(d['content']) if d['encoding']=='base64' else None
        except Exception as e:print(name,e);b=None
    if b is None or blob_id(b)!=expected:
        failed.append(name);continue
    dest.write_bytes(b);print('Verified:',name)
if failed:raise SystemExit('Unavailable exact source blobs: '+', '.join(failed))
print('All unchanged source files verified.')
