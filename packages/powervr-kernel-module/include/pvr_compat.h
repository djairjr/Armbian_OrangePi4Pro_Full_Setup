/* SPDX-License-Identifier: GPL-2.0-only */
/* Compatibility shims to build the Linux 6.18 drm/imagination driver on the vendor 6.6.98 kernel. Force-included (-include). */
#ifndef _PVR_COMPAT_H
#define _PVR_COMPAT_H
#include <linux/version.h>
#include <linux/string.h>
#include <linux/xarray.h>
#include <linux/dma-fence.h>
#include <drm/gpu_scheduler.h>

/* linux/string.h gained mem_is_zero() after 6.6 */
#ifndef mem_is_zero
static inline bool mem_is_zero(const void *s, size_t n) { return !memchr_inv(s, 0, n); }
#endif

/* 6.6 scheduler: no NO_HANG/RESET statuses (NOMINAL == "handled, restart the timeout") */
#define DRM_GPU_SCHED_STAT_NO_HANG DRM_GPU_SCHED_STAT_NOMINAL
#define DRM_GPU_SCHED_STAT_RESET   DRM_GPU_SCHED_STAT_NOMINAL

/* drm_sched_job_has_dependency() came with 6.12: walk the job's dependency xarray */
static inline bool drm_sched_job_has_dependency(struct drm_sched_job *job, struct dma_fence *fence)
{
	struct dma_fence *f;
	unsigned long index;

	xa_for_each(&job->dependencies, index, f) {
		if (f == fence)
			return true;
	}
	return false;
}

#include <linux/sizes.h>
#ifndef SZ_128G
#define SZ_128G _AC(0x2000000000, ULL)
#endif
#ifndef SZ_256G
#define SZ_256G _AC(0x4000000000, ULL)
#endif
#endif
