/*
@file mod_utils.c

*/

#include "mul/linux/kernel/mod_utils.h"

#include <asm/atomic.h>
#include <linux/types.h>
#include <linux/version.h>

#include "mul/base/defs.h"

// Taken from Linux kernel source: kernel/module.c; they may change from version
// to version. {
//
// Note: In kernel 6.5+, stricter UBSAN bounds checking with -fstrict-flex-arrays
// requires true flexible array members (attrs[]) instead of zero-length arrays
// (attrs[0]).
//
// In kernel 6.14+, nsections was removed and address moved to battr.private.

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 14, 0)

// Kernel 6.14+: nsections removed, address moved to battr.private.
// Use NULL-terminated grp.bin_attrs array for iteration.
struct module_sect_attrs {
	struct attribute_group grp;
	struct bin_attribute attrs[];
};

#define _MOD_SEC_NAME(__attr) ((__attr)->attr.name)
#define _MOD_SEC_ADDR(__attr) ((void*)((__attr)->private))
// Sentinel-style iteration: iterate via grp.bin_attrs, not attrs[]
#define _MOD_HAS_NSECTIONS 0
// Helper to get attribute by index (for kernel 6.14+)
#define _MOD_SEC_ATTR_PTR(ps, ix) ((ps)->grp.bin_attrs[ix])
// Get address from index
#define _MOD_SEC_ADDR_AT(ps, ix) ((void*)((ps)->grp.bin_attrs[ix]->private))

#elif LINUX_VERSION_CODE >= KERNEL_VERSION(5, 4, 52)

// Kernel 5.4.52 - 6.13.x
struct module_sect_attr {
	struct bin_attribute battr;
	unsigned long address;
};

struct module_sect_attrs {
	struct attribute_group grp;
	unsigned int nsections;
	struct module_sect_attr attrs[];	// Use [] not [0] for UBSAN compatibility
};

#define _MOD_SEC_NAME(__attr) ((__attr)->battr.attr.name)
#define _MOD_SEC_ADDR(__attr) ((void*)((__attr)->address))
#define _MOD_HAS_NSECTIONS 1
// Helper to get attribute by index (for kernel < 6.14)
#define _MOD_SEC_ATTR_PTR(ps, ix) (&((ps)->attrs[ix]))
// Get address from index
#define _MOD_SEC_ADDR_AT(ps, ix) ((void*)((ps)->attrs[ix].address))

#else

// Older kernels (pre-5.4.52)
struct module_sect_attr {
	struct module_attribute mattr;
	char *name;
	unsigned long address;
};

struct module_sect_attrs {
	struct attribute_group grp;
	unsigned int nsections;
	struct module_sect_attr attrs[];	// Use [] not [0] for UBSAN compatibility
};

#define _MOD_SEC_NAME(__attr) ((__attr)->name)
#define _MOD_SEC_ADDR(__attr) ((void*)((__attr)->address))
#define _MOD_HAS_NSECTIONS 1
// Helper to get attribute by index (for kernel < 6.14)
#define _MOD_SEC_ATTR_PTR(ps, ix) (&((ps)->attrs[ix]))
// Get address from index
#define _MOD_SEC_ADDR_AT(ps, ix) ((void*)((ps)->attrs[ix].address))

#endif

// }

int kmod_find_sec_of(const struct module *mod, const char *sec_name)
{
	if (mod) {
		const struct module_sect_attrs *ps = mod->sect_attrs;
		int ix;
#if _MOD_HAS_NSECTIONS
		for (ix = 0; ix < ps->nsections; ++ix) {
			if (strcmp(sec_name, _MOD_SEC_NAME(&(ps->attrs[ix]))) == 0) {
				return ix;
			}
		}
#else
		// Kernel 6.14+: iterate via NULL-terminated grp.bin_attrs
		const struct bin_attribute * const *bp = ps->grp.bin_attrs;
		for (ix = 0; bp && bp[ix]; ++ix) {
			if (strcmp(sec_name, _MOD_SEC_NAME(bp[ix])) == 0) {
				return ix;
			}
		}
#endif
	}
	return -1;
}

void kmod_print_symbols_this(void)
{
	kmod_print_symbols(&__this_module);
}

static int find_sec_by_name(
		const struct module_sect_attrs *ps, const char *name)
{
	int ix;
#if _MOD_HAS_NSECTIONS
	for (ix = 0; ix < ps->nsections; ++ix) {
		if (strcmp(name, _MOD_SEC_NAME(&(ps->attrs[ix]))) == 0) {
			return ix;
		}
	}
#else
	// Kernel 6.14+: iterate via NULL-terminated grp.bin_attrs
	const struct bin_attribute * const *bp = ps->grp.bin_attrs;
	for (ix = 0; bp && bp[ix]; ++ix) {
		if (strcmp(name, _MOD_SEC_NAME(bp[ix])) == 0) {
			return ix;
		}
	}
#endif
	return -1;
}

static int find_init_sec(const struct module_sect_attrs *ps)
{
	// @todo: what if both ".init_array" and ".ctors" are present?
	// Guess this shall never happen.
	int ix = find_sec_by_name(ps, ".init_array");
	if (ix < 0) { ix = find_sec_by_name(ps, ".ctors"); }
	return ix;
}

static int find_fini_sec(const struct module_sect_attrs *ps)
{
	// @todo: what if both ".fini_array" and ".dtors" are present?
	// Guess this shall never happen.
	int ix = find_sec_by_name(ps, ".fini_array");
	if (ix < 0) { ix = find_sec_by_name(ps, ".dtors"); }
	return ix;
}

void kmod_print_symbols(const struct module *mod)
{
	int ix;

	if (!mod) { return; }

#if _MOD_HAS_NSECTIONS
	printk(KERN_INFO "addr=%p, %p, %u; %p, %u; klp_info: %p\n", mod,
			mod->sect_attrs, mod->sect_attrs->nsections,
			mod->kallsyms, mod->kallsyms->num_symtab, mod->klp_info);
#else
	printk(KERN_INFO "addr=%p, %p; %p, %u; klp_info: %p\n", mod,
			mod->sect_attrs,
			mod->kallsyms, mod->kallsyms->num_symtab, mod->klp_info);
#endif
	if (mod->kallsyms) {
		for (ix = 0; ix < mod->kallsyms->num_symtab; ++ix) {
			printk(KERN_INFO "sym-%u: %u; %s: %u, %p\n", ix,
					mod->kallsyms->symtab[ix].st_info,
					mod->kallsyms->strtab + mod->kallsyms->symtab[ix].st_name,
					mod->kallsyms->symtab[ix].st_shndx,
					(void*)(mod->kallsyms->symtab[ix].st_value));
		}
	}

	{
		const struct module_sect_attrs *ps = mod->sect_attrs;
#if _MOD_HAS_NSECTIONS
		for (ix = 0; ix < ps->nsections; ++ix) {
			printk(KERN_INFO "sec-%u: %s: %p\n", ix,
					_MOD_SEC_NAME(_MOD_SEC_ATTR_PTR(ps, ix)),
					_MOD_SEC_ADDR_AT(ps, ix));
		}
#else
		const struct bin_attribute * const *bp = ps->grp.bin_attrs;
		for (ix = 0; bp && bp[ix]; ++ix) {
			printk(KERN_INFO "sec-%u: %s: %p\n", ix,
					_MOD_SEC_NAME(bp[ix]),
					_MOD_SEC_ADDR(bp[ix]));
		}
#endif
		ix = find_init_sec(ps);
		if (ix >=0) {
			void **px = (void**)_MOD_SEC_ADDR_AT(ps, ix);
			printk(KERN_INFO "init: %d, %s; addr=%p\n", ix,
					_MOD_SEC_NAME(_MOD_SEC_ATTR_PTR(ps, ix)),
					_MOD_SEC_ADDR_AT(ps, ix));
			int j = 0;
			for (; px[j] != 0; ++j) {
				printk("init @%d: %p\n", j, px[j]);
			}
		}
		ix = find_fini_sec(ps);
		if (ix >=0) {
			void **px = (void**)_MOD_SEC_ADDR_AT(ps, ix);
			printk(KERN_INFO "fini: %d, %s; addr=%p\n", ix,
					_MOD_SEC_NAME(_MOD_SEC_ATTR_PTR(ps, ix)),
					_MOD_SEC_ADDR_AT(ps, ix));
			int j = 0;
			for (; px[j] != 0; ++j) {
				printk("fini @%d: %p\n", j, px[j]);
			}
		}
	}
}

static atomic_t _initFnHasRun = ATOMIC_INIT(false);
static atomic_t _finiFnHasRun = ATOMIC_INIT(false);

int kmod_run_init(int force)
{
	int cnt = 0;
	int hasRun = false;
	(void)atomic_try_cmpxchg(&_initFnHasRun, &hasRun, true);
	DBG_ONLY(printk("%s: %d, %d\n", __func__, hasRun, force);)
	if (force || !hasRun) {
		struct module *mod = &__this_module;
		struct module_sect_attrs *ps = mod->sect_attrs;
		int ix = find_init_sec(ps);
		if (ix >=0) {
			void **px = (void**)_MOD_SEC_ADDR_AT(ps, ix);
			/*printk("init: %d, %s: %p\n", ix,
					_MOD_SEC_NAME(_MOD_SEC_ATTR_PTR(ps, ix)),
					_MOD_SEC_ADDR_AT(ps, ix));
			*/
			int j;
			for (j = 0; px[j] != 0; ++j) {
				DBG_ONLY(printk("init @%d: %p\n", j, px[j]);)
				((void (*)(void))(px[j]))();
			}
			cnt = j;
		}
	}
	return cnt;
}

int kmod_run_fini(int force)
{
	int cnt = 0;
	int hasRun = false;
	(void)atomic_try_cmpxchg(&_finiFnHasRun, &hasRun, true);
	if (force || !hasRun) {
		struct module *mod = &__this_module;
		struct module_sect_attrs *ps = mod->sect_attrs;
		int ix = find_fini_sec(ps);
		if (ix >=0) {
			void **px = (void**)_MOD_SEC_ADDR_AT(ps, ix);
			/*printk("fini: %d, %s: %p\n", ix,
					_MOD_SEC_NAME(_MOD_SEC_ATTR_PTR(ps, ix)),
					_MOD_SEC_ADDR_AT(ps, ix));
			*/

			int j;
			for (j = 0; px[j] != 0; ++j) {
				DBG_ONLY(printk(KERN_INFO "fini @%d: %p\n", j, px[j]);)
				//printk("fini @%d: %p\n", j, px[j]);
				((void (*)(void))(px[j]))();
			}
			cnt = j;
		}
		DBG_ONLY(printk("fini done: %d\n", cnt);)
	}

	return cnt;
}

static int kmod_pfx_match(const char *sPfx, unsigned int len, const char *name)
{
	for (unsigned int i = 0; i < len; ++i) {
		// We don't need to check the length of name or its ending '\0':
		// when that is reached, the following condition will be true.
		if (name[i] != sPfx[i]) {
			return 0;
		}
	}
	return 1;
}

int kmod_run_fn_pfx(const char *sPfx, unsigned int len)
{
	const struct module *mod = &__this_module;

	int cnt = 0;
	int ix;

#if _MOD_HAS_NSECTIONS
	DBG_ONLY(printk(KERN_INFO "%s: addr=%p, %p, %u; %p, %u; klp_info: %p\n",
			__func__, mod, mod->sect_attrs, mod->sect_attrs->nsections,
			mod->kallsyms, mod->kallsyms->num_symtab, mod->klp_info);)
#else
	DBG_ONLY(printk(KERN_INFO "%s: addr=%p, %p; %p, %u; klp_info: %p\n",
			__func__, mod, mod->sect_attrs,
			mod->kallsyms, mod->kallsyms->num_symtab, mod->klp_info);)
#endif
	if (mod->kallsyms) {
		for (ix = 0; ix < mod->kallsyms->num_symtab; ++ix) {
			if (kmod_pfx_match(sPfx, len,
					mod->kallsyms->strtab + mod->kallsyms->symtab[ix].st_name))
			{
				DBG_ONLY(printk("run fn-%d/%d: %p\n", cnt, ix,
						(void*)(mod->kallsyms->symtab[ix].st_value));)
				((void (*)(void))(mod->kallsyms->symtab[ix].st_value))();
				++cnt;
			}
		}
	}

	return cnt;
}

