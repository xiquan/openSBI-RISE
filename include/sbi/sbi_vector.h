/*
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 RISCstar Solutions.
 *
 * Authors:
 *   Dave Patel <dave.patel@riscstar.com>
 */

#ifndef __SBI_VECTOR_H__
#define __SBI_VECTOR_H__

#include <sbi/sbi_types.h>

#define SBI_MAX_VLENB CONFIG_SBI_MAX_VLENB

struct sbi_vector_context {
	unsigned long vcsr;
	unsigned long vstart;

	/* size depends on VLEN */
	uint8_t vregs[32 * SBI_MAX_VLENB];
};

void sbi_vector_save(struct sbi_vector_context *dst);
void sbi_vector_restore(const struct sbi_vector_context *src);
int sbi_vector_domain_init(struct sbi_domain *dom);
void sbi_vector_domain_exit(struct sbi_domain *dom);

#endif //__SBI_VECTOR_H__

