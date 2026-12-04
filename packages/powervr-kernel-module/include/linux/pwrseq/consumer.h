/* SPDX-License-Identifier: GPL-2.0-only */
/* Stub for the 6.6.98 vendor kernel, which has no power-sequencing subsystem. The vendor devicetree does not use "gpu-power". */
#ifndef _PVR_COMPAT_PWRSEQ_CONSUMER_H
#define _PVR_COMPAT_PWRSEQ_CONSUMER_H
#include <linux/err.h>
struct device;
struct pwrseq_desc;
static inline struct pwrseq_desc *devm_pwrseq_get(struct device *dev, const char *target) { return ERR_PTR(-ENODEV); }
static inline int pwrseq_power_on(struct pwrseq_desc *desc) { return -ENODEV; }
static inline int pwrseq_power_off(struct pwrseq_desc *desc) { return -ENODEV; }
#endif
