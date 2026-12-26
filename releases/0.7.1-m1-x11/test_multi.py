"""Offline-only. Test the Mesa model selector and the M1 wait interval logic."""
from pathlib import Path
import tempfile,re,subprocess
root=Path('/opt/mvk/work/mesa/src/panfrost')
model=(root/'model/pan_model.c').read_text()
q=(root/'vulkan/csf/panvk_vX_gpu_queue.c').read_text()
ninja=Path('/opt/mvk/build/android-bionic/build.ninja').read_text()
link=next(l for l in ninja.splitlines() if 'libvulkan_panfrost.so:' in l and 'libpanvk_v' in l)
arches={int(a) for a in re.findall(r'libpanvk_v(\d+)\.a\b',link)}
assert arches=={6,7,9,10,11,12,13,14}
rows=re.findall(r'_MODEL\(PAN_PROD_ID\((\d+),\s*(\d+),\s*(\d+)\),\s*(?:(\d+),\s*)?"([^"]+)"',model)
assert {int(r[0]) for r in rows}==arches
selector=model[model.index('pan_get_model(uint64_t'):]
selector=selector[:selector.index('\n}')+2]
table=''.join('{(%s<<16)|(%s<<8)|%s,%s,"%s"},\n'%(a,b,c,v or 0,n) for a,b,c,v,n in rows)
initial=next(l for l in q.splitlines() if 'int64_t mv_slice_ns =' in l)
step=next(l for l in q.splitlines() if 'mv_slice_ns = MIN2' in l)
code=r'''
#include <stddef.h>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define MIN2(a,b) ((a)<(b)?(a):(b))
#define ARRAY_SIZE(x) (sizeof(x)/sizeof(x[0]))
struct pan_model {uint32_t gpu_prod_id,gpu_variant; const char *name;};
static const struct pan_model pan_model_list[]={
'''+table+r'''};
static uint32_t pan_prod_id(uint64_t id){
 return ((id>>28)<<16)|(((id>>24)&15)<<8)|((id>>16)&15);
}
static const struct pan_model *
'''+selector+r'''
int main(void){
 for(unsigned i=0;i<ARRAY_SIZE(pan_model_list);i++){
   const struct pan_model *p=&pan_model_list[i];
   uint64_t k=p->gpu_prod_id;
   uint64_t id=((k>>16)<<28)|(((k>>8)&15)<<24)|((k&15)<<16);
   const struct pan_model *m=pan_get_model(id,p->gpu_variant);
   assert(m && !strcmp(m->name,p->name));
 }
 assert(!strcmp(pan_get_model(0xb8a31030u,4)->name,"G615"));
 assert(!pan_get_model(0xb8a31030u,255));
 assert(!pan_get_model(0x80000000u,0));
 int64_t expected[]={125000,250000,500000,1000000,1000000};
'''+initial+r'''
 for(int i=0;i<5;i++){
   assert(mv_slice_ns==expected[i]);
'''+step+r'''
 }
 printf("PASS %zu Mesa model rows, unknown IDs rejected, CSF wait backoff\n",ARRAY_SIZE(pan_model_list));
}
'''
with tempfile.TemporaryDirectory() as d:
 subprocess.run(['cc','-Wall','-Werror','-x','c','-','-o',d+'/test'],input=code,text=True,check=True)
 subprocess.run([d+'/test'],check=True)
print('Linked PanVK architectures:',sorted(arches))
