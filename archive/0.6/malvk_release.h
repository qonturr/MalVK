/* SPDX-License-Identifier: MIT
 * MalVK 0.6. Android consumes ownership of a sync_file from an exportable
 * VkFence. Keep a second descriptor until that slot can safely be reused.
 */
#include "vk_queue.h"
#include "panvk_priv_bo.h"
#include <poll.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

static VkResult
malvk_release_impl(VkQueue handle, uint32_t count, const VkSemaphore *sems,
              VkImage image, int *out, enum mv_path *path)
{
   VK_FROM_HANDLE(vk_queue, q, handle);
   struct vk_device *device = q->base.device;
   VkDevice d = vk_device_to_handle(device);
   const struct vk_device_dispatch_table *v = &device->dispatch_table;
   if (!count || count > 16 || !out || !v->GetFenceFdKHR)
      return vk_common_QueueSignalReleaseImageANDROID(handle, count, sems, image, out);

   *path = MV_NATIVE;
   unsigned idx = q->malvk_frame % ARRAY_SIZE(q->malvk_slots);
   struct malvk_slot *slot = &q->malvk_slots[idx];
   /* Prefer the oldest slot. If busy, check the rest before waiting.
    * Only reclaim a descriptor after its sync_file has signalled. */
   if (slot->pending_plus_one) {
      for (unsigned i = 0; i < ARRAY_SIZE(q->malvk_slots); ++i) {
         struct malvk_slot *candidate =
            &q->malvk_slots[(idx + i) % ARRAY_SIZE(q->malvk_slots)];
         struct pollfd test = { .fd = candidate->pending_plus_one - 1,
                                .events = POLLIN };
         if (!candidate->pending_plus_one ||
             (poll(&test, 1, 0) == 1 && test.revents == POLLIN)) {
            if (i) p_atomic_inc(&mv_skips);
            slot = candidate;
            if (slot->pending_plus_one) close(test.fd);
            slot->pending_plus_one = 0;
            break;
         }
      }
   }
   VkResult r;
   if (slot->pending_plus_one) {
      struct pollfd p = { .fd = slot->pending_plus_one - 1, .events = POLLIN };
      p_atomic_inc(&mv_waits);
      int ret;
      do { ret = poll(&p, 1, 100); } while (ret < 0 && errno == EINTR);
      if (ret != 1 || !(p.revents & POLLIN)) {
         p_atomic_inc(&mv_idle);
         r = v->QueueWaitIdle(handle);
         if (r != VK_SUCCESS) return r;
      }
      close(p.fd);
      slot->pending_plus_one = 0;
   }
   if (!slot->fence) {
      const VkExportFenceCreateInfo ex = {
         .sType = VK_STRUCTURE_TYPE_EXPORT_FENCE_CREATE_INFO,
         .handleTypes = VK_EXTERNAL_FENCE_HANDLE_TYPE_SYNC_FD_BIT,
      };
      const VkFenceCreateInfo fc = {
         .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .pNext = &ex,
      };
      VkFence tmp;
      r = v->CreateFence(d, &fc, NULL, &tmp);
      if (r != VK_SUCCESS) return r;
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
   r = v->QueueSubmit2(handle, 1, &submit, slot->fence);
   if (r != VK_SUCCESS) return r;

   const VkFenceGetFdInfoKHR fi = {
      .sType = VK_STRUCTURE_TYPE_FENCE_GET_FD_INFO_KHR,
      .fence = slot->fence, .handleType = VK_EXTERNAL_FENCE_HANDLE_TYPE_SYNC_FD_BIT,
   };
   int fd = -1;
   r = v->GetFenceFdKHR(d, &fi, &fd);
   bool exported = r == VK_SUCCESS;
   if (!exported) {
      /* Binary semaphore already consumed. Do not retry the submission. */
      if (!q->malvk_fallbacks++) mesa_logw("MalVK export failed %d", r);
      r = v->WaitForFences(d, 1, &slot->fence, VK_TRUE, UINT64_MAX);
      if (r == VK_SUCCESS) r = v->ResetFences(d, 1, &slot->fence);
      if (r != VK_SUCCESS) return r;
      fd = -1;
   } else if (fd >= 0) {
      int copy = fcntl(fd, F_DUPFD_CLOEXEC, 0);
      if (copy < 0) {
         p_atomic_inc(&mv_idle);
         r = v->QueueWaitIdle(handle);
         if (r != VK_SUCCESS) { close(fd); return r; }
      } else {
         slot->pending_plus_one = copy + 1;
      }
   }
   *out = fd;
   if (!(q->malvk_frame++ % 300)) {
#define MV_READ(x) ((unsigned long long)p_atomic_read_relaxed(&panvk_mem_stats.x))
      mesa_logi("MalVK BC created=%llu,%llu,%llu,%llu,%llu rawKiB=%llu spills=%llu remats=%llu",
                MV_READ(malvk_bc_created[0]), MV_READ(malvk_bc_created[1]),
                MV_READ(malvk_bc_created[2]), MV_READ(malvk_bc_created[3]),
                MV_READ(malvk_bc_created[4]), MV_READ(bytes[PANVK_MEM_BC_RAW]) / 1024,
                MV_READ(bc_spills), MV_READ(bc_remats));
#undef MV_READ
      mesa_logi("MalVK 0.6 native frame=%u fallbacks=%u", q->malvk_frame,
                q->malvk_fallbacks);
   }
   return VK_SUCCESS;
}
static VkResult
malvk_release(VkQueue handle, uint32_t count, const VkSemaphore *sems,
              VkImage image, int *out)
{
   enum mv_path path = count ? MV_COMMON : MV_ZERO;
   VkResult result = malvk_release_impl(handle, count, sems, image, out, &path);
   mv_event(path, result, 0);
   return result;
}
