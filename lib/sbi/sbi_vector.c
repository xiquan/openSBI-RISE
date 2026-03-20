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
#include <sbi/sbi_scratch.h>
#include <sbi/sbi_heap.h>

#ifdef OPENSBI_CC_SUPPORT_VECTOR

static inline unsigned long vector_vlenb(void)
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

#define READ_CSR(dst, csr)				\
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
	READ_CSR(dst->vcsr,   vcsr);
	READ_CSR(dst->vstart, vstart);

#undef READ_CSR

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
#define WRITE_CSR(csr, val)			\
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
	WRITE_CSR(vcsr,   src->vcsr);
	WRITE_CSR(vstart, src->vstart);
#undef WRITE_CSR
}

int sbi_vector_domain_init(struct sbi_domain *dom)
{
	if (!dom)
		return SBI_EINVAL;

	csr_set(CSR_MSTATUS, MSTATUS_VS);
	ulong vlenb = vector_vlenb();

	if (vlenb > SBI_MAX_VLENB) {
		sbi_printf("[Vector ERR:] vlenb range error\n");
		return SBI_ERR_BAD_RANGE;
	}

	csr_clear(CSR_MSTATUS, MSTATUS_VS);

	if (dom->vec_ctx)
		return SBI_OK;

	struct sbi_vector_context *v;
	v = sbi_zalloc(sizeof(*v));

	if (!v) {
		sbi_printf("vector alloc failed\n");
		return SBI_ENOMEM;
	}

	return SBI_OK;
}

void sbi_vector_domain_exit(struct sbi_domain *dom)
{
       if (!dom || !dom->vec_ctx)
               return;

       sbi_free(dom->vec_ctx);
       dom->vec_ctx = NULL;
}

#else

void sbi_vector_save(struct sbi_vector_context *dst)
{
}

void sbi_vector_restore(const struct sbi_vector_context *src)
{
}

int sbi_vector_domain_init(void)
{
	return SBI_OK;
}

void sbi_vector_domain_exit(struct sbi_domain *dom)
{
	(void) dom;
	return;
}

#endif /* OPENSBI_CC_SUPPORT_VECTOR */
