/* SPDX-License-Identifier: MIT
 * MalVK on-device regression test. Use a real EGL native sync_file, create
 * temporary Vulkan imports independently of Wine or a game, count fds.
 */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <vulkan/vulkan.h>
#include <stdlib.h>
#include <stdio.h>
#include <dlfcn.h>
#include <dirent.h>
#include <unistd.h>
#include <poll.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(2); } } while (0)
#define VK(x) do { VkResult r=(x); if (r!=VK_SUCCESS) {fprintf(stderr,"FAIL line %d %d %s\n",__LINE__,r,#x);exit(3);} } while (0)
#define GET(f) PFN_##f f = (PFN_##f)lookup(instance,#f);CHECK(f)
static int count_fd(void) {
   DIR *d = opendir("/proc/self/fd"); CHECK(d);
   int n=0;
   struct dirent *entry;
   while ((entry=readdir(d))) if (entry->d_name[0]!='.') ++n;
   closedir(d); return n;
}

static int native_fence(void) {
   EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);
   CHECK(d!=EGL_NO_DISPLAY && eglInitialize(d,NULL,NULL));
   CHECK(strstr(eglQueryString(d,EGL_EXTENSIONS),"EGL_ANDROID_native_fence_sync"));
   const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_NONE};
   const EGLint ctxattr[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
   const EGLint pbattr[]={EGL_WIDTH,8,EGL_HEIGHT,8,EGL_NONE};
   EGLConfig cfg; EGLint n=0;
   CHECK(eglChooseConfig(d,attr,&cfg,1,&n)&&n);
   EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattr);
   EGLSurface surf=eglCreatePbufferSurface(d,cfg,pbattr);
   CHECK(ctx!=EGL_NO_CONTEXT && surf!=EGL_NO_SURFACE && eglMakeCurrent(d,surf,surf,ctx));
   PFNEGLCREATESYNCKHRPROC make=(PFNEGLCREATESYNCKHRPROC)eglGetProcAddress("eglCreateSyncKHR");
   PFNEGLDESTROYSYNCKHRPROC destroy=(PFNEGLDESTROYSYNCKHRPROC)eglGetProcAddress("eglDestroySyncKHR");
   PFNEGLDUPNATIVEFENCEFDANDROIDPROC get=(PFNEGLDUPNATIVEFENCEFDANDROIDPROC)eglGetProcAddress("eglDupNativeFenceFDANDROID");
   CHECK(make && destroy && get);
   glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT);
   EGLSyncKHR sync=make(d,EGL_SYNC_NATIVE_FENCE_ANDROID,NULL);
   CHECK(sync!=EGL_NO_SYNC_KHR);
   glFlush();
   int fd=get(d,sync);
   CHECK(fd>=0);
   struct pollfd poller={fd,POLLIN,0};
   CHECK(poll(&poller,1,1500)==1 && poller.revents==POLLIN);
   CHECK(destroy(d,sync));
   eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
   eglDestroySurface(d,surf);eglDestroyContext(d,ctx);eglTerminate(d);
   return fd;
}

int main(int argc,char **argv){
   setbuf(stdout,NULL);
   CHECK(argc==3);
   const int count=atoi(argv[2]);CHECK(count>0 && count<=2048);
   const int source=native_fence();
   void *lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
   if (!lib) {puts(dlerror());return 2;}
   PFN_vkGetInstanceProcAddr lookup=(PFN_vkGetInstanceProcAddr)dlsym(lib,"vk_icdGetInstanceProcAddr");
   CHECK(lookup);
   VkInstance instance=NULL;
   GET(vkCreateInstance);
   VkApplicationInfo ai={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="MalVK FD probe",.apiVersion=VK_API_VERSION_1_2};
   VkInstanceCreateInfo ci={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&ai};
   VK(vkCreateInstance(&ci,NULL,&instance));
   GET(vkEnumeratePhysicalDevices);GET(vkCreateDevice);GET(vkDestroyInstance);
   GET(vkDestroyDevice);GET(vkCreateFence);GET(vkResetFences);GET(vkDestroyFence);
   GET(vkImportFenceFdKHR);GET(vkWaitForFences);GET(vkGetFenceStatus);
   GET(vkCreateSemaphore);GET(vkDestroySemaphore);GET(vkImportSemaphoreFdKHR);
   GET(vkGetDeviceQueue);GET(vkQueueSubmit);
   VkPhysicalDevice gpu;uint32_t countP=1;
   VK(vkEnumeratePhysicalDevices(instance,&countP,&gpu));CHECK(countP);
   float pri=1;
   VkDeviceQueueCreateInfo qc={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueCount=1,.pQueuePriorities=&pri};
   const char *names[]={"VK_KHR_external_fence_fd","VK_KHR_external_semaphore_fd"};
   VkDeviceCreateInfo dc={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qc,.enabledExtensionCount=2,.ppEnabledExtensionNames=names};
   VkDevice d;VK(vkCreateDevice(gpu,&dc,NULL,&d));
   VkQueue queue;vkGetDeviceQueue(d,0,0,&queue);
   VkFenceCreateInfo fc={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
   VkFence f;VK(vkCreateFence(d,&fc,NULL,&f));
   VkSemaphoreCreateInfo sc={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
   VkSemaphore s;VK(vkCreateSemaphore(d,&sc,NULL,&s));
   const VkPipelineStageFlags stage=VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
   const VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.waitSemaphoreCount=1,.pWaitSemaphores=&s,.pWaitDstStageMask=&stage};
   int leaks=0;
   const char *modes[]={"reset-unused","wait","get-status","semaphore","already-signaled"};
   for (int mode=0;mode<5;mode++) {
      int initial=0;
      for (int i=0;i<=count;i++) {
         int fd=mode==4?-1:dup(source);
         CHECK(mode==4||fd>=0);
         if (mode==3) {
            VkImportSemaphoreFdInfoKHR si={.sType=VK_STRUCTURE_TYPE_IMPORT_SEMAPHORE_FD_INFO_KHR,.semaphore=s,.flags=VK_SEMAPHORE_IMPORT_TEMPORARY_BIT,.handleType=VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT,.fd=fd};
            VK(vkImportSemaphoreFdKHR(d,&si));VK(vkQueueSubmit(queue,1,&submit,f));
         } else {
            VkImportFenceFdInfoKHR fi={.sType=VK_STRUCTURE_TYPE_IMPORT_FENCE_FD_INFO_KHR,.fence=f,.flags=VK_FENCE_IMPORT_TEMPORARY_BIT,.handleType=VK_EXTERNAL_FENCE_HANDLE_TYPE_SYNC_FD_BIT,.fd=fd};
            VK(vkImportFenceFdKHR(d,&fi));
         }
         if (mode==2) {VK(vkGetFenceStatus(d,f));}
         else if(mode!=0) {VK(vkWaitForFences(d,1,&f,VK_TRUE,1000000000ull));}
         VK(vkResetFences(d,1,&f));
         if (!i)initial=count_fd();
      }
      int final=count_fd();
      printf("%s count=%d fds=%d->%d delta=%+d\n",modes[mode],count,initial,final,final-initial);
      leaks+=final!=initial;
      if (final>512) break;
   }
   vkDestroyFence(d,f,NULL);vkDestroySemaphore(d,s,NULL);
   vkDestroyDevice(d,NULL);vkDestroyInstance(instance,NULL);
   close(source);
   puts(leaks ? "FAIL fd count changed" : "PASS fd count stable");
   return leaks?4:0;
}
