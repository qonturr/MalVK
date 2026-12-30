#include <vulkan/vulkan.h>
#include <stdio.h>
#include <poll.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#define OK(x) do {VkResult result=(x);if(result){printf("FAIL %s %d\n",#x,result);exit(1);}}while(0)
static VkDevice dev;
static VkSemaphore gate;
static uint64_t ns(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;}
static void *signal_gate(void *data){
   usleep(30000);
   VkSemaphoreSignalInfo si={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO,.semaphore=gate,.value=*(uint64_t*)data};
   OK(vkSignalSemaphore(dev,&si));
   return NULL;
}
int main(void){
   setbuf(stdout,NULL);
   VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="MalVK native test",.apiVersion=VK_API_VERSION_1_2};
   VkInstanceCreateInfo ci={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app};
   VkInstance instance;
   OK(vkCreateInstance(&ci,NULL,&instance));
   VkPhysicalDevice gpu;
   uint32_t count=1;
   OK(vkEnumeratePhysicalDevices(instance,&count,&gpu));
   if(!count)return 2;
   VkPhysicalDeviceProperties props;
   vkGetPhysicalDeviceProperties(gpu,&props);
   VkPhysicalDeviceTimelineSemaphoreFeatures ft={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES};
   VkPhysicalDeviceFeatures2 features={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,.pNext=&ft};
   vkGetPhysicalDeviceFeatures2(gpu,&features);
   VkPhysicalDeviceExternalFenceInfo fi={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_FENCE_INFO,.handleType=VK_EXTERNAL_FENCE_HANDLE_TYPE_SYNC_FD_BIT};
   VkExternalFenceProperties fp={.sType=VK_STRUCTURE_TYPE_EXTERNAL_FENCE_PROPERTIES};
   vkGetPhysicalDeviceExternalFenceProperties(gpu,&fi,&fp);
   printf("gpu=%s timeline=%u fence=%u\n",props.deviceName,ft.timelineSemaphore,fp.externalFenceFeatures);
   if(!ft.timelineSemaphore||!(fp.externalFenceFeatures&VK_EXTERNAL_FENCE_FEATURE_EXPORTABLE_BIT))return 3;
   float priority=0.5;
   VkDeviceQueueCreateInfo qci={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueCount=1,.pQueuePriorities=&priority};
   const char *ext=VK_KHR_EXTERNAL_FENCE_FD_EXTENSION_NAME;
   VkDeviceCreateInfo dc={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.pNext=&ft,.queueCreateInfoCount=1,.pQueueCreateInfos=&qci,.enabledExtensionCount=1,.ppEnabledExtensionNames=&ext};
   OK(vkCreateDevice(gpu,&dc,NULL,&dev));
   PFN_vkGetFenceFdKHR getfd=(PFN_vkGetFenceFdKHR)vkGetDeviceProcAddr(dev,"vkGetFenceFdKHR");
   if(!getfd)return 4;
   VkQueue q;
   vkGetDeviceQueue(dev,0,0,&q);
   VkSemaphoreTypeCreateInfo type={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,.semaphoreType=VK_SEMAPHORE_TYPE_TIMELINE};
   VkSemaphoreCreateInfo sc={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,.pNext=&type};
   OK(vkCreateSemaphore(dev,&sc,NULL,&gate));
   VkExportFenceCreateInfo ec={.sType=VK_STRUCTURE_TYPE_EXPORT_FENCE_CREATE_INFO,.handleTypes=fi.handleType};
   VkFenceCreateInfo fc={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,.pNext=&ec};
   VkFence f;
   OK(vkCreateFence(dev,&fc,NULL,&f));
   int pass=1;
   for(uint64_t i=1;i<=5 && pass;i++){
      VkPipelineStageFlags stage=VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
      VkTimelineSemaphoreSubmitInfo timeline={.sType=VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO,.waitSemaphoreValueCount=1,.pWaitSemaphoreValues=&i};
      VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.pNext=&timeline,.waitSemaphoreCount=1,.pWaitSemaphores=&gate,.pWaitDstStageMask=&stage};
      pthread_t thread;
      if(pthread_create(&thread,NULL,signal_gate,&i)) return 5;
      uint64_t a=ns();
      OK(vkQueueSubmit(q,1,&submit,f));
      uint64_t b=ns();
      VkFenceGetFdInfoKHR get={.sType=VK_STRUCTURE_TYPE_FENCE_GET_FD_INFO_KHR,.fence=f,.handleType=fi.handleType};
      int fd=-1;
      OK(getfd(dev,&get,&fd));
      uint64_t c=ns();
      struct pollfd poller={fd,POLLIN,0};
      int early=fd<0?-1:poll(&poller,1,0);
      pthread_join(thread,NULL);
      int late=fd<0?-1:poll(&poller,1,500);
      printf("submit_us=%llu export_us=%llu early=%d late=%d events=%d\n",(unsigned long long)(b-a)/1000,(unsigned long long)(c-b)/1000,early,late,poller.revents);
      pass=early==0 && late==1 && poller.revents==POLLIN;
      if(fd>=0)close(fd);
      OK(vkQueueWaitIdle(q));
   }
   vkDestroyFence(dev,f,NULL);vkDestroySemaphore(dev,gate,NULL);vkDestroyDevice(dev,NULL);vkDestroyInstance(instance,NULL);
   puts(pass?"PASS":"SYNCHRONOUS");
   return pass?0:6;
}
