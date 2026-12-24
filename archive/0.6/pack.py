import hashlib,json,zipfile,sys
from pathlib import Path
name='libvulkan_freedreno.so'
so=Path(name).read_bytes()
assert so[:4]==b'\x7fELF' and so[18:20]==b'\xb7\x00' and b'MalVK 0.6 ns=' in so
fast=b'MalVK Fast sampler' in so
if fast != ('--fast' in sys.argv):
 raise RuntimeError('Built sampler mode differs from requested package')
variant='-Fast' if fast else ''
meta=dict(schemaVersion=1,name="MalVK-0.6"+variant+"-G615",description=("Experimental reduced mip filtering. " if fast else "")+"Fence slot selection and wait counters. Mesa PanVK Kbase 26.3.1 p0175.",author="MalVK / zenithblue-oss / Mesa contributors",packageVersion="0.6",vendor="Mesa",driverVersion="MalVK-0.6"+variant,minApi=29,libraryName=name)
dest=Path(meta['name']+'.zip')
with zipfile.ZipFile(dest,'w') as z:
 for path,data in [(name,so),('meta.json',json.dumps(meta).encode())]:
  z.writestr(zipfile.ZipInfo(path),data,compress_type=zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(dest) as z:assert z.testzip() is None
print(hashlib.sha256(dest.read_bytes()).hexdigest())

