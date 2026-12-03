/* SPDX-License-Identifier: GPL-2.0 */
/*
 * O kernel atual nao tem o nucleo de "vendor storage" da Rockchip
 * (drivers/soc/rockchip/rk_vendor_storage.c), so o kernel do fabricante.
 * O driver de NAND registra nele as suas funcoes de leitura/escrita; sem o
 * nucleo nao ha a quem registrar. O dispositivo /dev/vendor_storage do
 * proprio driver (rknand_vendor_storage_init) continua existindo.
 */
#ifndef RKNANDW_RK_VENDOR_STORAGE_H
#define RKNANDW_RK_VENDOR_STORAGE_H

static inline int rk_vendor_register(void *read, void *write)
{
	return 0;
}

#endif
