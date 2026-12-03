// SPDX-License-Identifier: GPL-2.0
/*
 * Nomes que a FTL pre-compilada da Rockchip (rk_zftl_arm32.S /
 * rk_ftlv5_arm32.S) chama e que o kernel atual nao exporta mais com esse nome.
 * O montador nao passa pelas renomeacoes do pre-processador, entao precisamos
 * de simbolos reais, locais ao modulo:
 *   - printk()       : hoje e macro; so _printk/vprintk sao exportados;
 *   - usleep_range() : hoje e inline sobre usleep_range_state();
 *   - __aeabi_unwind_cpp_pr0/1/2 : so existem com CONFIG_ARM_UNWIND; o kernel
 *     das caixas usa frame pointer. Nunca sao executados.
 * Inclusoes minimas: <linux/delay.h> traria o inline de usleep_range.
 * (Mesma solucao do port rknand/hataketsu.)
 */
#include <linux/linkage.h>
#include <linux/printk.h>
#include <linux/stdarg.h>

extern void usleep_range_state(unsigned long min, unsigned long max,
			       unsigned int state);
#define SHIM_TASK_UNINTERRUPTIBLE 0x00000002U

#undef printk
int printk(const char *fmt, ...);
void usleep_range(unsigned long min, unsigned long max);
void __aeabi_unwind_cpp_pr0(void);
void __aeabi_unwind_cpp_pr1(void);
void __aeabi_unwind_cpp_pr2(void);

int printk(const char *fmt, ...)
{
	va_list args;
	int r;

	va_start(args, fmt);
	r = vprintk(fmt, args);
	va_end(args);
	return r;
}

void usleep_range(unsigned long min, unsigned long max)
{
	usleep_range_state(min, max, SHIM_TASK_UNINTERRUPTIBLE);
}

void __aeabi_unwind_cpp_pr0(void) { }
void __aeabi_unwind_cpp_pr1(void) { }
void __aeabi_unwind_cpp_pr2(void) { }
