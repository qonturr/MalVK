"""Host only. Exercise the release implementation with a fake Vulkan dispatch."""
import tempfile, subprocess
from pathlib import Path
src=Path(__file__).with_name('malvk_release.h').read_text()
body=src[src.index('static VkResult'):src.index('   if (!(q->malvk_frame')]
assert 'GetFenceFdKHR' not in body and 'QueueWaitIdle' not in body
code=r'''
#include <vulkan/vulkan.h>
#include <assert.h>
#include <stdio.h>
struct vk_device_dispatch_table {
 PFN_vkCreateFence CreateFence;
 PFN_vkQueueSubmit2 QueueSubmit2;
 PFN_vkWaitForFences WaitForFences;
 PFN_vkResetFences ResetFences;
};
struct vk_device { struct vk_device_dispatch_table dispatch_table; };
struct malvk_slot { VkFence fence; };
struct vk_queue {struct {struct vk_device *device;} base;struct malvk_slot malvk_slots[1];};
enum mv_path {MV_NATIVE,MV_COMMON};
static int fail,created,submitted,waited,reset,mv_waits;
#define VK_FROM_HANDLE(t,x,h) struct t *x=(struct t *)(h)
#define vk_device_to_handle(d) ((VkDevice)(d))
#define vk_queue_set_lost(...) VK_ERROR_DEVICE_LOST
#define vk_common_QueueSignalReleaseImageANDROID(...) VK_INCOMPLETE
#define mesa_loge(...) ((void)0)
#define p_atomic_inc(x) (++*(x))
static VkResult make(VkDevice d,const VkFenceCreateInfo *c,const VkAllocationCallbacks *a,VkFence *f){
 assert(!c->pNext && !c->flags);created++;
 if(fail==1)return VK_ERROR_OUT_OF_HOST_MEMORY;
 *f=(VkFence)1;return VK_SUCCESS;
}
static VkResult submit(VkQueue q,uint32_t n,const VkSubmitInfo2 *s,VkFence f){
 assert(n==1 && f && s->waitSemaphoreInfoCount==16);
 for(int j=0;j<16;j++)assert(s->pWaitSemaphoreInfos[j].semaphore==(VkSemaphore)(uintptr_t)(j+1));
 submitted++;return fail==2?VK_ERROR_DEVICE_LOST:VK_SUCCESS;
}
static VkResult waitf(VkDevice d,uint32_t n,const VkFence *f,VkBool32 all,uint64_t t){
 assert(n==1 && *f && all && t==2000000000ull);
 waited++;return fail==3?VK_TIMEOUT:fail==4?VK_ERROR_DEVICE_LOST:VK_SUCCESS;
}
static VkResult resetf(VkDevice d,uint32_t n,const VkFence *f){
 assert(n==1 && *f && waited>reset);
 reset++;return fail==5?VK_ERROR_DEVICE_LOST:VK_SUCCESS;
}
''' + body + r'''
 return VK_SUCCESS;
}
int main(void){
 struct vk_device dev={{make,submit,waitf,resetf}};
 VkSemaphore sems[17];
 for(int i=0;i<17;i++)sems[i]=(VkSemaphore)(uintptr_t)(i+1);
 for(fail=0;fail<=5;fail++){
   struct vk_queue q={.base.device=&dev};
   enum mv_path path=MV_COMMON;
   int fd=8;
   created=submitted=waited=reset=0;
   for(int i=0;i<(fail?1:5000);i++){
     VkResult r=malvk_release_impl((VkQueue)&q,16,sems,0,&fd,&path);
     assert(r==(!fail?VK_SUCCESS:fail==1?VK_ERROR_OUT_OF_HOST_MEMORY:VK_ERROR_DEVICE_LOST));
     assert(fd==-1 && path==MV_NATIVE);
   }
   assert(created==1 && submitted==(fail?fail>1:5000));
   assert(waited==(fail?fail>2:5000) && reset==(fail?fail==5:5000));
   assert(malvk_release_impl((VkQueue)&q,17,sems,0,&fd,&path)==VK_INCOMPLETE);
   assert(malvk_release_impl((VkQueue)&q,0,sems,0,&fd,&path)==VK_INCOMPLETE);
 }
 puts("PASS 5000 releases, create/submit/timeout/device-lost/reset failures, boundaries 0/16/17");
}
'''
with tempfile.TemporaryDirectory() as d:
 subprocess.run(['cc','-Wall','-Werror','-x','c','-','-o',d+'/test'],input=code,text=True,check=True)
 subprocess.run([d+'/test'],check=True)
