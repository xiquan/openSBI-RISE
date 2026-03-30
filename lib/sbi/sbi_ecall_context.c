/*
 * SPDX-License-Identifier: BSD-2-Clause
 *
 */

#include <sbi/sbi_ecall.h>
#include <sbi/sbi_ecall_interface.h>
#include <sbi/sbi_error.h>
#include <sbi/sbi_trap.h>
#include <sbi/sbi_domain.h>
#include <sbi/sbi_console.h>
#include <sbi/sbi_string.h>

#define CONTEXT_DOMAIN   "trusted-domain"

static int sbi_ecall_context_secure_enter(void)
{
	struct sbi_domain *dom, *tdom = NULL;
	sbi_domain_for_each(dom)
	{
		if (!sbi_strcmp(dom->name, CONTEXT_DOMAIN)) {
			tdom = dom;
			break;
		}
	}
	if (tdom)
		sbi_domain_context_enter(tdom);
	return 0;
}

static int sbi_ecall_context_secure_exit(void)
{
	sbi_domain_context_exit();
	return 0;
}

static int sbi_ecall_context_handler(unsigned long extid, unsigned long funcid,
				  struct sbi_trap_regs *regs,
				  struct sbi_ecall_return *out)
{
	int ret = 0;

	switch (funcid) {
	case SBI_EXT_CONTEXT_ENTER:
		sbi_printf("sbi_ecall_context_handler: SBI_EXT_TEST_CONTEXT_ENTER\n");
		ret = sbi_ecall_context_secure_enter();
		break;
	case SBI_EXT_CONTEXT_EXIT:
		sbi_printf("sbi_ecall_context_handler: SBI_EXT_TEST_CONTEXT_EXIT\n");
		ret = sbi_ecall_context_secure_exit();
		break;
	default:
		ret = SBI_ENOTSUPP;
	}

	return ret;
}

struct sbi_ecall_extension ecall_context;

static int sbi_ecall_context_register_extensions(void)
{
	return sbi_ecall_register_extension(&ecall_context);
}

struct sbi_ecall_extension ecall_context = {
	.name			= "context",
	.extid_start		= SBI_EXT_CONTEXT,
	.extid_end		= SBI_EXT_CONTEXT,
	.register_extensions	= sbi_ecall_context_register_extensions,
	.handle			= sbi_ecall_context_handler,
};
