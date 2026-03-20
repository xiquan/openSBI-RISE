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

struct sbi_vector_context {
	unsigned long vcsr;
	unsigned long vstart;

	/* size depends on VLEN */
	uint8_t vregs[];
};

void sbi_vector_save(struct sbi_vector_context *dst);
void sbi_vector_restore(const struct sbi_vector_context *src);
unsigned long vector_vlenb(void);

#endif //__SBI_VECTOR_H__

