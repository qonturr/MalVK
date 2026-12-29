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
 VkApplicationInfo a={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="MalVK",.apiVersion=VK_API_VERSION_1_2};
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
 VkDevice d;TRY(vkCreateDevice(p,&dc,NULL,&d));
 GET(vkGetDeviceQueue) GET(vkQueueSubmit) GET(vkCreateFence) GET(vkWaitForFences) GET(vkDestroyFence) GET(vkDestroyDevice)
 VkQueue queue;vkGetDeviceQueue(d,j,0,&queue);
 GET(vkCreateBuffer) GET(vkGetBufferMemoryRequirements) GET(vkGetPhysicalDeviceMemoryProperties)
 GET(vkAllocateMemory) GET(vkBindBufferMemory) GET(vkMapMemory) GET(vkUnmapMemory)
 GET(vkCreateCommandPool) GET(vkAllocateCommandBuffers) GET(vkBeginCommandBuffer)
 GET(vkCmdFillBuffer) GET(vkCmdPipelineBarrier) GET(vkEndCommandBuffer)
 GET(vkDestroyCommandPool) GET(vkDestroyBuffer) GET(vkFreeMemory)
 VkBuffer b; VkBufferCreateInfo bi={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=65536,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT};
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
 TRY(vkBeginCommandBuffer(cmd,&cb));vkCmdFillBuffer(cmd,b,0,65536,0xdeadca11);
 VkMemoryBarrier mb={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
 vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);
 TRY(vkEndCommandBuffer(cmd));
 VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cmd};

 VkFence fence;VkFenceCreateInfo fc={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
 TRY(vkCreateFence(d,&fc,NULL,&fence));TRY(vkQueueSubmit(queue,1,&submit,fence));TRY(vkWaitForFences(d,1,&fence,1,3000000000ULL));
 void *data;TRY(vkMapMemory(d,m,0,65536,0,&data));
 for(int k=0;k<16384;k++)if(((uint32_t*)data)[k]!=0xdeadca11){printf("Mismatch %d\n",k);return 7;}
 puts("65536 bytes verified");
 vkUnmapMemory(d,m);vkDestroyCommandPool(d,pool,NULL);vkDestroyBuffer(d,b,NULL);vkFreeMemory(d,m,NULL);
 vkDestroyFence(d,fence,NULL);vkDestroyDevice(d,NULL);vkDestroyInstance(i,NULL);puts("PASS");return 0;
}
