# rknandw: driver de NAND da Rockchip (drivers/rk_nand do Rockchip 6.1,
# intocado) sobre a FTL fechada do fabricante, para kernel atual.
obj-m := rknandw.o
rknandw-y := rk_nand_base.o rk_nand_blk.o compat/shims.o compat/shims2.o

# A FTL: objetos pre-compilados da Rockchip, mantidos como assembler.
ifdef CONFIG_THUMB2_KERNEL
rknandw-y += rk_ftl_arm_v7_thumb.o
else
rknandw-y += rk_zftl_arm32.o rk_ftlv5_arm32.o
endif

# Compat so nos .c da Rockchip (shims.c e o assembler ficam de fora).
CFLAGS_rk_nand_base.o := -DRKNANDW_BASE -include $(src)/compat/compat.h
CFLAGS_rk_nand_blk.o  := -include $(src)/compat/compat.h
ccflags-y += -I$(src) -I$(src)/compat/include
