/*
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2026 RISCstar Solutions.
 *
 * Authors:
 *	 Dave Patel <dave.patel@riscstar.com>
 */

#include <sbi/sbi_domain.h>
#include <sbi/riscv_encoding.h>
#include <sbi/riscv_asm.h>
#include <sbi/sbi_vector.h>
#include <sbi/sbi_types.h>
#include <sbi/sbi_hart.h>
#include <sbi/sbi_error.h>
#include <sbi/sbi_console.h>

#ifdef OPENSBI_CC_SUPPORT_VECTOR

unsigned long vector_vlenb(void)
{
	unsigned long vlenb = 0;

	asm volatile (
		".option push\n\t"
		".option arch, +v\n\t"
		"csrr %0, vlenb\n\t"
		".option pop\n\t"
		: "=r"(vlenb)
		:
		: "memory");

	return vlenb;
}

void sbi_vector_save(struct sbi_vector_context *dst)
{
	if (!dst)
		return;

#define vcsr_read(dst, csr)				\
	({						\
		asm volatile (				\
			"	.option push\n\t"	\
			"	.option arch, +v\n\t"	\
			"	csrr %0, " #csr "\n\t"	\
			"	.option pop\n\t"	\
			:	"=r"(dst)		\
			:				\
			:	"memory");		\
	})						\

	/* Step 1: Save CSRs */
	vcsr_read(dst->vcsr,   vcsr);
	vcsr_read(dst->vstart, vstart);

#undef vcsr_read

	ulong vlenb = vector_vlenb();
	uint8_t *base = dst->vregs;

	/* Step 3: Save vector registers */
#define SAVE_VREG(i)						\
	({							\
	asm volatile(						\
		"	.option push\n\t"			\
		"	.option arch, +v\n\t"			\
		"	vs8r.v v" #i ", (%0)\n\t"		\
		"	.option pop\n\t"			\
		::	"r"(base + (i) * vlenb)	: "memory");	\
	})							\

	SAVE_VREG(0);
	SAVE_VREG(8);
	SAVE_VREG(16);
	SAVE_VREG(24);

#undef SAVE_VREG
}

void sbi_vector_restore(const struct sbi_vector_context *src)
{
	if (!src)
		return;

	const uint8_t *base = src->vregs;
	ulong vlenb = vector_vlenb();

	/* Step 2: Restore vector registers */
#define RESTORE_VREG(i)					\
	({							\
	asm volatile(						\
		"	.option push\n\t"			\
		"	.option arch, +v\n\t"			\
		"	vl8r.v v" #i ", (%0)\n\t"		\
		"	.option pop\n\t"			\
		::	"r"(base + (i) * vlenb) : "memory");	\
	 })							\

	RESTORE_VREG(0);
	RESTORE_VREG(8);
	RESTORE_VREG(16);
	RESTORE_VREG(24);
#undef RESTORE_VREG

	/* Step 3: Restore CSR's last */
#define vcsr_write(csr, val)			\
	({					\
	asm volatile(				\
		"	.option push\n\t"	\
		"	.option arch, +v\n\t"	\
		"	csrw " #csr ", %0\n\t"	\
		"	.option pop\n\t"	\
		:				\
		:	"r"(val)		\
		:	"memory");		\
	 })					\

	/* Restore CSRs first */
	vcsr_write(vcsr,   src->vcsr);
	vcsr_write(vstart, src->vstart);
#undef vcsr_write
}

#else

void sbi_vector_save(struct sbi_vector_context *dst)
{
}

void sbi_vector_restore(const struct sbi_vector_context *src)
{
}

#endif /* OPENSBI_CC_SUPPORT_VECTOR */
