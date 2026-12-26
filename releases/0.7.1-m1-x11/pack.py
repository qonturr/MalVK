import hashlib,json,zipfile,sys
from pathlib import Path
name='libvulkan_freedreno.so'
so=Path(name).read_bytes()
assert so[:4]==b'\x7fELF' and so[18:20]==b'\xb7\x00' and b'MalVK 0.7.1 ns=' in so
fast=b'MalVK Fast sampler' in so
if fast != ('--fast' in sys.argv):
 raise RuntimeError('Built sampler mode differs from requested package')
assert b'MalVK M1: descriptor ring' in so
assert b'MalVK Auto4 X11 Present:' in so and b'MalVK Auto game=' in so and not fast and b'MalVK M1 Mali arch=' in so
exact=b'MalVK M1 BC Exact:' in so
assert exact == ('--exact' in sys.argv)
variant='-Stability-M1-Mali-Auto4-X11' + ('-BC-Exact' if exact else '')
meta=dict(schemaVersion=1,name="MalVK-0.7.1"+variant,description=("BC Exact may increase memory use. " if exact else "")+"Experimental ARM64 Mali Kbase JM/CSF. Experimental build. Mesa PanVK 26.3.0-devel p0175.",author="MalVK / zenithblue-oss / Mesa contributors",packageVersion="0.7.1",vendor="Mesa",driverVersion="MalVK-0.7.1"+variant,minApi=29,libraryName=name)
dest=Path(meta['name']+'.zip')
with zipfile.ZipFile(dest,'w') as z:
 for path,data in [(name,so),('meta.json',json.dumps(meta).encode())]:
  z.writestr(zipfile.ZipInfo(path),data,compress_type=zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(dest) as z:assert z.testzip() is None
print(hashlib.sha256(dest.read_bytes()).hexdigest())




