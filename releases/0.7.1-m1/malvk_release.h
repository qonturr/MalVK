/* SPDX-License-Identifier: MIT
 * MalVK 0.7.1 Stability. Complete the wait before returning -1 to Android.
 * No pending Android KCPU export. A failed submit is never retried. */
#include "vk_queue.h"
#include "panvk_priv_bo.h"

static VkResult
malvk_release_impl(VkQueue handle, uint32_t count, const VkSemaphore *sems,
              VkImage image, int *out, enum mv_path *path)
{
   VK_FROM_HANDLE(vk_queue, q, handle);
   struct vk_device *device = q->base.device;
   VkDevice d = vk_device_to_handle(device);
   const struct vk_device_dispatch_table *v = &device->dispatch_table;
   if (!count || count > 16 || !out)
      return vk_common_QueueSignalReleaseImageANDROID(handle, count, sems, image, out);

   *path = MV_NATIVE;
   *out = -1;
   struct malvk_slot *slot = &q->malvk_slots[0];
   if (!slot->fence) {
      const VkFenceCreateInfo fc = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
      VkFence tmp;
      VkResult created = v->CreateFence(d, &fc, NULL, &tmp);
      if (created != VK_SUCCESS)
         return created;
      slot->fence = tmp;
   }
   VkSemaphoreSubmitInfo waits[16];
   for (unsigned j = 0; j < count; ++j)
      waits[j] = (VkSemaphoreSubmitInfo) {
         .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
         .semaphore = sems[j], .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
      };
   const VkSubmitInfo2 submit = {
      .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
      .waitSemaphoreInfoCount = count, .pWaitSemaphoreInfos = waits,
   };
   VkResult r = v->QueueSubmit2(handle, 1, &submit, slot->fence);
   if (r != VK_SUCCESS)
      return r;
   p_atomic_inc(&mv_waits);
   r = v->WaitForFences(d, 1, &slot->fence, VK_TRUE, 2000000000ull);
   if (r != VK_SUCCESS) {
      mesa_loge("MalVK Stability: release wait failed (%d)", r);
      return vk_queue_set_lost(q, "MalVK release wait failed (%d)", r);
   }
   r = v->ResetFences(d, 1, &slot->fence);
   if (r != VK_SUCCESS)
      return vk_queue_set_lost(q, "MalVK release reset failed (%d)", r);
   if (!(q->malvk_frame++ % 300)) {
#define MV_READ(x) ((unsigned long long)p_atomic_read_relaxed(&panvk_mem_stats.x))
      mesa_logi("MalVK BC created=%llu,%llu,%llu,%llu,%llu rawKiB=%llu spills=%llu remats=%llu",
                MV_READ(malvk_bc_created[0]), MV_READ(malvk_bc_created[1]),
                MV_READ(malvk_bc_created[2]), MV_READ(malvk_bc_created[3]),
                MV_READ(malvk_bc_created[4]), MV_READ(bytes[PANVK_MEM_BC_RAW]) / 1024,
                MV_READ(bc_spills), MV_READ(bc_remats));
#undef MV_READ
      mesa_logi("MalVK 0.7.1 synchronous frame=%u fallbacks=%u", q->malvk_frame,
                q->malvk_fallbacks);
   }
   return VK_SUCCESS;
}
static VkResult
malvk_release(VkQueue handle, uint32_t count, const VkSemaphore *sems,
              VkImage image, int *out)
{
   enum mv_path path = count ? MV_COMMON : MV_ZERO;
   const int64_t begin_ns = os_time_get_nano();
   VkResult result = malvk_release_impl(handle, count, sems, image, out, &path);
   if (path == MV_NATIVE && result == VK_SUCCESS) {
      static uint64_t release_us, releases;
      p_atomic_add(&release_us, (uint64_t)(os_time_get_nano() - begin_ns) / 1000);
      uint64_t n = p_atomic_add_return(&releases, 1);
      if (n == 1 || !(n % 120)) {
         VK_FROM_HANDLE(vk_queue, queue, handle);
         struct panvk_physical_device *pd =
            to_panvk_physical_device(queue->base.device->physical);
         uint64_t priv = 0;
         for (unsigned k = 0; k < PANVK_MEM_KIND_COUNT; ++k)
            priv += p_atomic_read_relaxed(&panvk_mem_stats.bytes[k]);
         mesa_logi("MalVK Auto3 frames=%llu release_us=%llu heapKiB=%llu privateKiB=%llu idleSlabKiB=%llu",
                   (unsigned long long)n,
                   (unsigned long long)p_atomic_read(&release_us),
                   (unsigned long long)(p_atomic_read(&pd->memory.heap_used) >> 10),
                   (unsigned long long)(priv >> 10),
                   (unsigned long long)(p_atomic_read(&panvk_mem_stats.slab_cache_B) >> 10));
      }
   }
   mv_event(path, result, 0);
   return result;
}
