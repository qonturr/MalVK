/* SPDX-License-Identifier: MIT
 * Process-wide totals. WSI and Android can overlap, do not add them. */
#include <time.h>
static simple_mtx_t mv_lock = SIMPLE_MTX_INITIALIZER;
static unsigned mv_skips, mv_waits, mv_idle;
enum mv_path { MV_NATIVE, MV_ZERO, MV_COMMON, MV_WSI, MV_ERROR };
static void
mv_event(enum mv_path path, VkResult result, unsigned images)
{
   static uint64_t totals[5], last;
   static unsigned long long queued;
   struct timespec ts;
   simple_mtx_lock(&mv_lock);
   clock_gettime(CLOCK_MONOTONIC, &ts);
   const uint64_t now = (uint64_t)ts.tv_sec * 1000000000ull + ts.tv_nsec;
   if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
      path = MV_ERROR;
   ++totals[path];
   if (path == MV_WSI)
      queued += images;
   if (!last || now - last >= 1000000000ull) {
      last = now;
      mesa_logi("MalVK 0.6 ns=%llu native=%llu zero=%llu common=%llu wsi=%llu images=%llu errors=%llu skips=%u waits=%u idle=%u",
                (unsigned long long)now, (unsigned long long)totals[0],
                (unsigned long long)totals[1], (unsigned long long)totals[2],
                (unsigned long long)totals[3], queued, (unsigned long long)totals[4],
                p_atomic_read(&mv_skips), p_atomic_read(&mv_waits), p_atomic_read(&mv_idle));
   }
   simple_mtx_unlock(&mv_lock);
}
