"""Retrieve only the pinned header from Terasic's official board CD for local board use."""
import hashlib
import io
import os
from pathlib import Path
import re
import tempfile
import urllib.request
import zipfile

URL = ('https://download.terasic.com/downloads/cd-rom/de2-115/CD-ROM_Cypress_USB/'
       'DE2-115_v.3.0.6_SystemCD.zip')
SUFFIX = '/cy7c67200_device/pcd_asm.h'
EXPECTED = '4c09a27e6627784cd6022ea7cbc43e24283594f6dc3734eeb8fcd9604cc19b9f'

class OfficialZip(io.RawIOBase):
    def __init__(self):
        self.pos = 0
        _, self.size = self.part(0, 0)
    @staticmethod
    def part(a, b):
        request = urllib.request.Request(URL, headers={'Range':f'bytes={a}-{b}', 'Accept-Encoding':'identity'})
        with urllib.request.urlopen(request, timeout=45) as r:
            m = re.fullmatch(r'bytes (\d+)-(\d+)/(\d+)',r.headers.get('Content-Range',''))
            if r.status != 206 or not m or (int(m[1]),int(m[2])) != (a,b):
                raise ValueError('Terasic range request unavailable; set CYPRESS_PCD to your local CD header')
            data = r.read(b-a+2)
            if len(data)!=b-a+1: raise ValueError('truncated CD range')
            return data,int(m[3])
    def seekable(self): return True
    def tell(self): return self.pos
    def seek(self,n,whence=0):
        pos = n + (0,self.pos,self.size)[whence]
        if pos<0: raise OSError('negative seek')
        self.pos=pos; return pos
    def read(self,n=-1):
        n=min(self.size-self.pos, n if n>=0 else self.size)
        if n<=0:return b''
        if n>12*1024*1024:raise ValueError('unexpected ZIP directory/member size')
        data,size=self.part(self.pos,self.pos+n-1)
        if size!=self.size:raise ValueError('CD changed during lookup')
        self.pos+=len(data);return data

def pcd(cache):
    path=Path(os.environ.get('CYPRESS_PCD') or cache/'pcd_asm.h').resolve()
    if not path.exists() and 'CYPRESS_PCD' not in os.environ:
        with zipfile.ZipFile(OfficialZip()) as z:
            candidates=[i for i in z.infolist() if 'de2_115_usb_device/' in i.filename.lower() and i.filename.lower().endswith(SUFFIX)]
            if not candidates:raise ValueError('pinned Cypress USB DEVICE project missing from the board CD')
            for member in candidates:
                if member.file_size>300000:continue
                data=z.read(member)
                if hashlib.sha256(data).hexdigest()==EXPECTED:break
            else:raise ValueError('no matching Cypress PCD header on CD')
        path.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as f:f.write(data); tmp=f.name
        os.replace(tmp,path)
    if hashlib.sha256(path.read_bytes()).hexdigest()!=EXPECTED:raise ValueError('CYPRESS_PCD is not the v3.0.6 header required by this build')
    return path
