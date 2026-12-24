from pathlib import Path
src=Path('src/panfrost/vulkan')
rt=Path('src/vulkan/runtime')
def patch(file,key,new):
 text=file.read_text()
 if new in text:return
 assert text.count(key)==1,key
 file.write_text(text.replace(key,new))
patch(rt/'vk_queue.h','   VkSemaphore anb_semaphore;','''   VkSemaphore anb_semaphore;
   struct malvk_slot {
      VkFence fence;
      int pending_plus_one;
   } malvk_slots[8];
   unsigned malvk_frame, malvk_fallbacks;''')
patch(rt/'vk_queue.c','   if (queue->anb_semaphore != VK_NULL_HANDLE) {','''   for (unsigned i = 0; i < ARRAY_SIZE(queue->malvk_slots); ++i) {
      struct malvk_slot *slot = &queue->malvk_slots[i];
      if (slot->pending_plus_one)
         close(slot->pending_plus_one - 1);
      if (slot->fence) {
         struct vk_device *dev = queue->base.device;
         dev->dispatch_table.DestroyFence(vk_device_to_handle(dev), slot->fence, NULL);
      }
   }
   if (queue->anb_semaphore != VK_NULL_HANDLE) {''')
patch(rt/'vk_queue.c','#include "vk_queue.h"','#include "vk_queue.h"\n#ifdef VK_USE_PLATFORM_ANDROID_KHR\n#include <unistd.h>\n#endif')
(src/'malvk_release.h').write_text(Path(__file__).with_name('malvk_release.h').read_text())
p=src/'panvk_wsi.c'
key='VKAPI_ATTR VkResult VKAPI_CALL\npanvk_QueueSignalReleaseImageANDROID'
patch(p,key,'#include "malvk_release.h"\n'+key)
p.write_text(p.read_text().replace('vk_common_QueueSignalReleaseImageANDROID(', 'malvk_release('))
patch(src/'panvk_priv_bo.h','   uint64_t bc_spills,','   uint64_t malvk_bc_created[5];\n   uint64_t bc_spills,')
patch(src/'panvk_image.c','   *pImage = panvk_image_to_handle(image);','''   if (image->bc_emul && image->bc_lowmem < 5)
      p_atomic_inc(&panvk_mem_stats.malvk_bc_created[image->bc_lowmem]);
   *pImage = panvk_image_to_handle(image);''')
(src/'malvk_counters.h').write_text(Path(__file__).with_name('counters.h').read_text())
key='VKAPI_ATTR VkResult VKAPI_CALL\npanvk_QueuePresentKHR'
patch(p,key,'#include "malvk_counters.h"\n'+key)
patch(p,'''   if (likely(!panvk_fps_enabled()))
      return wsi_QueuePresentKHR(queue, pPresentInfo);

   const uint64_t now = os_time_get_nano();
   VkResult result = wsi_QueuePresentKHR(queue, pPresentInfo);''','''   bool track = panvk_fps_enabled();
   const uint64_t now = track ? os_time_get_nano() : 0;
   VkResult result = wsi_QueuePresentKHR(queue, pPresentInfo);
   mv_event(MV_WSI, result, pPresentInfo->swapchainCount);
   if (!track)
      return result;''')

import sys
fast = '--fast' in sys.argv
p=src/'panvk_vX_sampler.c'
key='   sampler->desc_count = 1;'
patch(p,key,'''#include "malvk_sampler.h"
   sampler->desc_count = 1;''')
(src/'malvk_sampler.h').write_text(Path(__file__).with_name('fast.h').read_text() if fast else '/* Original filtering */\n')
patch(p,'static void\npanvk_sampler_fill_desc', '#include "util/log.h"\nstatic void\npanvk_sampler_fill_desc')
