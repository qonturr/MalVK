#include <stdint.h>
#include <poll.h>
#include <time.h>
#include <unistd.h>
#include <dirent.h>
#include <string.h>
static uint64_t now_us(void){
 struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);
 return (uint64_t)t.tv_sec*1000000+t.tv_nsec/1000;
}
static int count_fd(void){
 DIR *dir=opendir("/proc/self/fd");if(!dir)return -1;
 int n=0;while(readdir(dir))n++;
 closedir(dir);return n;
}
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#define GET(f) PFN_##f f=(PFN_##f)g(i,#f); if(!f){puts(#f " missing");return 2;}
#define TRY(x) do{VkResult r=(x);printf("%s: %d\n",#x,r);if(r)return 3;}while(0)
int main(int argc,char**argv){
 setbuf(stdout,NULL);
 void *h=dlopen(argc>1?argv[1]:"libvulkan.so",RTLD_NOW);
 if(!h){puts(dlerror());return 1;}
 PFN_vkGetInstanceProcAddr g=(PFN_vkGetInstanceProcAddr)dlsym(h,argc>1?"vk_icdGetInstanceProcAddr":"vkGetInstanceProcAddr");
 if(!g)return 1;
 VkInstance i=NULL;
 GET(vkCreateInstance)
 VkApplicationInfo a={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName=argc>2?argv[2]:"MalVK",.apiVersion=VK_API_VERSION_1_2};
 VkInstanceCreateInfo ci={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&a};
 TRY(vkCreateInstance(&ci,NULL,&i));
 GET(vkEnumeratePhysicalDevices) GET(vkGetPhysicalDeviceProperties2) GET(vkGetPhysicalDeviceFeatures)
 GET(vkGetPhysicalDeviceQueueFamilyProperties) GET(vkCreateDevice) GET(vkDestroyInstance)
 uint32_t n=1;VkPhysicalDevice p;
 TRY(vkEnumeratePhysicalDevices(i,&n,&p));if(!n){puts("No GPU");return 4;}
 VkPhysicalDeviceDriverProperties dp={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES};
 VkPhysicalDeviceProperties2 props={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,.pNext=&dp};
 vkGetPhysicalDeviceProperties2(p,&props);
 VkPhysicalDeviceFeatures f;vkGetPhysicalDeviceFeatures(p,&f);
 printf("%s %s %s BC=%u clip=%u multi=%u\n",props.properties.deviceName,dp.driverName,dp.driverInfo,f.textureCompressionBC,f.shaderClipDistance,f.multiViewport);
 VkQueueFamilyProperties q[32]; n=32;vkGetPhysicalDeviceQueueFamilyProperties(p,&n,q);
 unsigned j=0;while(j<n&&!(q[j].queueFlags&VK_QUEUE_GRAPHICS_BIT))j++;if(j==n)return 5;
 float priority=1;
 VkDeviceQueueCreateInfo qc={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=j,.queueCount=1,.pQueuePriorities=&priority};
 VkDeviceCreateInfo dc={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qc};
 const char *anb="VK_ANDROID_native_buffer";
 GET(vkEnumerateDeviceExtensionProperties)
 VkExtensionProperties exts[512];uint32_t nx=512;
 TRY(vkEnumerateDeviceExtensionProperties(p,NULL,&nx,exts));
 for(unsigned k=0;k<nx;k++)if(!strcmp(exts[k].extensionName,anb)){dc.enabledExtensionCount=1;dc.ppEnabledExtensionNames=&anb;}
 VkDevice d;TRY(vkCreateDevice(p,&dc,NULL,&d));
 GET(vkGetDeviceQueue) GET(vkQueueSubmit) GET(vkCreateSemaphore) GET(vkDestroySemaphore) GET(vkQueueWaitIdle) GET(vkDestroyDevice)
 VkQueue queue;vkGetDeviceQueue(d,j,0,&queue);
 GET(vkCreateBuffer) GET(vkGetBufferMemoryRequirements) GET(vkGetPhysicalDeviceMemoryProperties)
 GET(vkAllocateMemory) GET(vkBindBufferMemory) GET(vkMapMemory) GET(vkUnmapMemory)
 GET(vkCreateCommandPool) GET(vkAllocateCommandBuffers) GET(vkBeginCommandBuffer)
 GET(vkCmdFillBuffer) GET(vkCmdPipelineBarrier) GET(vkEndCommandBuffer)
 GET(vkDestroyCommandPool) GET(vkDestroyBuffer) GET(vkFreeMemory)
 VkBuffer b; VkBufferCreateInfo bi={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=8388608,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT};
 TRY(vkCreateBuffer(d,&bi,NULL,&b));
 VkMemoryRequirements req;vkGetBufferMemoryRequirements(d,b,&req);
 VkPhysicalDeviceMemoryProperties mem;vkGetPhysicalDeviceMemoryProperties(p,&mem);
 unsigned t=0,mask=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
 while(t<mem.memoryTypeCount&&(!(req.memoryTypeBits&(1u<<t))||(mem.memoryTypes[t].propertyFlags&mask)!=mask))t++;
 if(t==mem.memoryTypeCount)return 6;
 VkMemoryAllocateInfo ai={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=req.size,.memoryTypeIndex=t};
 VkDeviceMemory m;TRY(vkAllocateMemory(d,&ai,NULL,&m));TRY(vkBindBufferMemory(d,b,m,0));
 VkCommandPool pool;VkCommandPoolCreateInfo pc={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.queueFamilyIndex=j};
 TRY(vkCreateCommandPool(d,&pc,NULL,&pool));
 VkCommandBuffer cmd; VkCommandBufferAllocateInfo ca={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=pool,.commandBufferCount=1};
 TRY(vkAllocateCommandBuffers(d,&ca,&cmd));
 VkCommandBufferBeginInfo cb={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};

 GET(vkGetDeviceProcAddr) GET(vkResetCommandPool)
 typedef VkResult (*release_fn)(VkQueue,uint32_t,const VkSemaphore*,VkImage,int*);
 release_fn release=(release_fn)vkGetDeviceProcAddr(d,"vkQueueSignalReleaseImageANDROID");
 if(!release)release=(release_fn)g(i,"vkQueueSignalReleaseImageANDROID");
 if(!release){puts("No release function");return 9;}
 VkSemaphore sem;
 VkSemaphoreCreateInfo si={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
 TRY(vkCreateSemaphore(d,&si,NULL,&sem));
 void *data;TRY(vkMapMemory(d,m,0,bi.size,0,&data));
 int pending=0,valid=0,baseline=0;
 for(unsigned trial=0;trial<4;trial++){
    if(vkResetCommandPool(d,pool,0))return 11;
    if(vkBeginCommandBuffer(cmd,&cb))return 12;
    uint32_t pattern=0x5ca10000u+trial;
    vkCmdFillBuffer(cmd,b,0,bi.size,pattern);
    VkMemoryBarrier mb={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);
    if(vkEndCommandBuffer(cmd))return 13;
    VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cmd,.signalSemaphoreCount=1,.pSignalSemaphores=&sem};
    if(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE))return 14;
    int fd=-1;
    uint64_t start=now_us();
    VkResult result=release(queue,1,&sem,VK_NULL_HANDLE,&fd);
    uint64_t ret=now_us();
    if(result){printf("release error %d\n",result);return 15;}
    int early=-1;
    if(fd>=0){
       valid++;
       struct pollfd poller={fd,POLLIN,0};
       early=poll(&poller,1,0);
       if(early==0)pending++;
       if(poll(&poller,1,1500)!=1 || poller.revents!=POLLIN){puts("invalid completion");return 16;}
       close(fd);
    }
    uint64_t end=now_us();
    for(unsigned k=0;k<bi.size/4;k++)if(((volatile uint32_t*)data)[k]!=pattern){
       printf("Mismatch trial=%u index=%u\n",trial,k);return 17;
    }
    int nfd=count_fd();
    if(trial==1)baseline=nfd;
    printf("trial=%u release_us=%llu poll_us=%llu early=%d fds=%d\n",trial,(unsigned long long)(ret-start),(unsigned long long)(end-ret),early,nfd);
 }
 printf("valid=%d pending=%d delta=%d\n",valid,pending,count_fd()-baseline);
 TRY(vkQueueWaitIdle(queue));
 vkDestroySemaphore(d,sem,NULL);
 vkUnmapMemory(d,m);vkDestroyCommandPool(d,pool,NULL);vkDestroyBuffer(d,b,NULL);vkFreeMemory(d,m,NULL);
 vkDestroyDevice(d,NULL);vkDestroyInstance(i,NULL);
 puts(valid?"PASS bridge":"PASS synchronous only");return (argc>2 ? valid==0 : pending>0)?0:18;
}
