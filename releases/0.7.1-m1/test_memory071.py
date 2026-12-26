"""Offline-only checks. No device file, driver loading or GPU access."""
from pathlib import Path
import tempfile,subprocess,re
root=Path('/opt/mvk/work/mesa/src/panfrost')
k=root/'lib/kmod'
c=(k/'kbase_kmod.c').read_text()
q=(root/'vulkan/csf/panvk_vX_gpu_queue.c').read_text()
def extract(s,a,b):
 start=s.index(a)
 return s[start:s.index(b,start)]
flags=(k/'mali_base_common_kernel.h').read_text()
flagdefs='\n'.join(re.findall(r'^#define BASE_MEM_(?:PROT_\w+|COHERENT_LOCAL|COHERENT_SYSTEM|SAME_VA|UNCACHED_GPU) .*$',flags,re.M))
alias=extract(c,'static bool\nmalvk_alias_flags','void\nkbase_kmod_alias_destroy')
assert c.count('kbase_bo->malvk_native_flags = alloc_flags;')==1
assert c.count('alloc_flags = req.out.flags;')==2
assert 'ringbuf->bo, map_op.va.start, ringbuf->size, 2' in q
assert 'MalVK M1: blocked CSF job' in q
guard=extract(q,'   pan_kmod_flush_bo_map_syncs(dev->kmod.dev);\n   if (kbase_kmod_csf_has_error','   uint32_t touched = 0;')
assert c.count('p_atomic_set(&kd->csf_error, true);')==2
sync=extract(c,'      int ret = pan_kmod_ioctl(dev->fd, KBASE_IOCTL_MEM_SYNC, &req);','   }\n\n   return 0;')
source=r'''
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include <sys/mman.h>
typedef uint64_t base_mem_alloc_flags;
#define container_of(p,t,f) ((t*)((char*)(p)-offsetof(t,f)))
#define mesa_loge(...) ((void)0)
#define mesa_logi_once(...) ((void)0)
#define ARRAY_SIZE(x) (sizeof(x)/sizeof(x[0]))
struct pan_kmod_dev {int fd;};
struct kbase_kmod_dev {struct pan_kmod_dev base; bool is_csf,csf_error;};
struct pan_kmod_bo {struct pan_kmod_dev *dev; uint64_t size;};
struct kbase_kmod_bo {struct pan_kmod_bo base; int dmabuf_fd;bool same_va;uint64_t gpu_va,malvk_native_flags;};
struct base_mem_aliasing_info {uint64_t handle,offset,length;};
union kbase_ioctl_mem_alias {struct {uint64_t flags,stride,nents,aliasing_info;} in; struct {uint64_t gpu_va;} out;};
struct kbase_ioctl_mem_free {uint64_t gpu_addr;};
#define kbase_kmod_page_size() 4096
#define KBASE_IOCTL_MEM_ALIAS 1
#define KBASE_IOCTL_MEM_FREE 2
static int fail,calls,releases;
static uint64_t observed;
static int ioctl(int fd,int op,void *arg){
 if(op==2){releases++;return 0;}
 union kbase_ioctl_mem_alias *r=arg;
 calls++;observed=r->in.flags;
 assert(r->in.stride==4 && r->in.nents==2);
 struct base_mem_aliasing_info *ai=(void*)r->in.aliasing_info;
 for(int i=0;i<2;i++)assert(ai[i].handle==4096 && ai[i].length==4 && !ai[i].offset);
 return fail==1?-1:0;
}
#define mmap(...) (fail==2?MAP_FAILED:(void*)0x20000)
#define munmap(...) ((void)0)
#define pan_kmod_ioctl(...) (fail?-1:0)
#define p_atomic_set(p,v) (*(p)=(v))
#define kbase_kmod_csf_has_error(d) (((struct kbase_kmod_dev *)(d))->csf_error)
#define pan_kmod_flush_bo_map_syncs(d) ((void)0)
#define vk_queue_set_lost(...) (-4)
struct testdev {struct {struct pan_kmod_dev *dev;} kmod;};
static int submit(struct testdev *dev){
''' +guard+ r'''
 return 0;
}
static int flush(struct pan_kmod_dev *dev){
''' +sync+ r'''
 return 0;
}
''' + flagdefs +'\n'+alias+r'''
int main(void){
 struct kbase_kmod_dev d={.is_csf=true};
 struct testdev t={.kmod.dev=&d.base};
 struct kbase_kmod_bo b={.base={&d.base,16384},.gpu_va=4096,.same_va=true,.dmabuf_fd=-1};
 for(unsigned mode=0;mode<16;mode++){
   b.malvk_native_flags=BASE_MEM_PROT_CPU_WR|BASE_MEM_PROT_GPU_EX|
     ((mode&1)?BASE_MEM_COHERENT_LOCAL:0)|((mode&2)?BASE_MEM_COHERENT_SYSTEM:0)|
     ((mode&4)?BASE_MEM_UNCACHED_GPU:0)|((mode&8)?BASE_MEM_SAME_VA:0);
   calls=0;
   uint64_t val=kbase_kmod_alias_create(&b.base,4096,16384,2);
   bool good=mode==8||mode==9||mode==10;
   assert(!!val==good && calls==good);
   if(good)assert(observed==(13u|((mode&1)?2048u:0)|((mode&2)?1024u:0)));
 }
 b.malvk_native_flags=BASE_MEM_SAME_VA|BASE_MEM_COHERENT_LOCAL;
 for(fail=1;fail<=2;fail++)assert(!kbase_kmod_alias_create(&b.base,4096,16384,2));
 assert(releases==1);
 fail=0;calls=0;
 assert(!kbase_kmod_alias_create(&b.base,8192,16384,2));
 assert(!kbase_kmod_alias_create(&b.base,4096,32768,2));
 b.dmabuf_fd=4;
 assert(!kbase_kmod_alias_create(&b.base,4096,16384,2)&&!calls);
 assert(!flush(&d.base)&&!submit(&t));
 fail=1;assert(flush(&d.base)==-1 && submit(&t)==-4);
 fail=0;assert(!flush(&d.base)&&submit(&t)==-4);
 puts("PASS 16 domain combinations, alias and map failures, wrong source/size/import, persistent sync failure guard");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 subprocess.run(['cc','-std=c11','-Wall','-Werror','-x','c','-','-o',tmp+'/test'],input=source,text=True,check=True)
 subprocess.run([tmp+'/test'],check=True)
