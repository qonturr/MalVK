/* SPDX-License-Identifier: MIT
 * Experimental quality override, only in the Fast distribution. */
   VkSamplerCreateInfo fast;
   if (!sampler->vk.ycbcr_conversion && !pCreateInfo->compareEnable &&
       !pCreateInfo->unnormalizedCoordinates && !pCreateInfo->flags &&
       sampler->vk.reduction_mode == VK_SAMPLER_REDUCTION_MODE_WEIGHTED_AVERAGE &&
       pCreateInfo->minFilter == VK_FILTER_LINEAR &&
       pCreateInfo->magFilter == VK_FILTER_LINEAR &&
       pCreateInfo->minLod == 0 && pCreateInfo->maxLod >= 1 &&
       (pCreateInfo->anisotropyEnable ||
        pCreateInfo->mipmapMode == VK_SAMPLER_MIPMAP_MODE_LINEAR)) {
      fast = *pCreateInfo;
      fast.anisotropyEnable = VK_FALSE;
      fast.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
      pCreateInfo = &fast;
      static int changed;
      int n = p_atomic_inc_return(&changed);
      if ((n & (n - 1)) == 0)
         mesa_logi("MalVK Fast sampler overrides=%d", n);
   }
