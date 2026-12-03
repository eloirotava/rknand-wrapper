// SPDX-License-Identifier: GPL-2.0
/*
 * Mais dois nomes que a FTL pre-compilada (rk_zftl_arm32.S) chama e que o
 * kernel atual so tem como inline, sem simbolo exportado:
 *   - PDE_DATA()          : 5.17 virou pde_data(), inline (inode->i_private);
 *   - jiffies_to_msecs()  : inline quando HZ divide 1000 (HZ=250 nas caixas).
 * Definimos funcoes com outro nome (os headers ja tem os inline) e as
 * expomos com o nome antigo por alias de assembly.
 */
#include <linux/proc_fs.h>
#include <linux/jiffies.h>
#include <linux/fs.h>

void *rknandw_pde_data(const struct inode *inode);
unsigned int rknandw_jiffies_to_msecs(const unsigned long j);

void *rknandw_pde_data(const struct inode *inode)
{
	return pde_data(inode);
}

unsigned int rknandw_jiffies_to_msecs(const unsigned long j)
{
	return jiffies_to_msecs(j);
}

asm(".global PDE_DATA\n.set PDE_DATA, rknandw_pde_data\n"
    ".global jiffies_to_msecs\n.set jiffies_to_msecs, rknandw_jiffies_to_msecs\n");
