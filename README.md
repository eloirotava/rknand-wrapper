# rknand-wrapper

The **Rockchip NAND driver** (`drivers/rk_nand` from the Rockchip
`develop-6.1` kernel, including Rockchip's FTL), **unmodified**, running on a
current mainline kernel (Armbian `armhf`, 7.2/7.3) on RK3228/RK3229 TV boxes,
so the raw NAND keeps its vendor FTL layout and appears as a normal block
device (`rknand*`), including the partitions written by the original
firmware.

`vendor/` is the Rockchip directory exactly as published
(`ORIGEM-vendor.txt`: last commit `daf27963218f`, 2023-05-20). Everything
that depends on the new kernel lives in `compat/` and two build-time
`patches/`. The module is `rknandw.ko`.

## About the FTL

Rockchip ships its FTL only as pre-compiled ARM code in assembler form
(`rk_ftl_arm_v7_thumb.S`, `rk_ftlv5_arm32.S`, `rk_zftl_arm32.S`) inside its
public GPL kernel tree. Those files are redistributed here unchanged, as in
the Rockchip repository; there is no source for them.

## What had to change

| where | what | why |
|---|---|---|
| `compat/compat.h` (forced `-include`) | `del_timer` → `timer_delete`, `complete_and_exit` → `kthread_complete_and_exit`, request → disk via the queue, removed queue flags, `QUEUE_FLAG_DISCARD` | API drift from 5.15 to 7.x, without editing the vendor C files |
| `compat/shims.c` | real `printk`, `usleep_range` and `__aeabi_unwind_cpp_pr*` symbols local to the module | the pre-compiled FTL calls them by name; today they are macros/inlines or exist only with `CONFIG_ARM_UNWIND` (same approach as the earlier hataketsu port) |
| `compat/shims2.c` | `PDE_DATA` and `jiffies_to_msecs` exposed by assembler alias | inline-only in current kernels (5.17 rename; `HZ=250`) |
| `patches/0001-bloco-assinaturas-e-remocao.patch` | `block_device_operations` `open`/`release` signatures; keep the queue until `del_gendisk` | 6.5 API change; losing the queue first crashes the kernel on `rmmod` |
| `patches/0002-descarregar.patch` | clean unload: stop the GC thread and close the FTL before tearing down the block device, free `/proc/rknand`, buffers, tag set, timer, IRQ (with the right `dev_id`) and misc devices | the vendor driver was built-in and never unloaded; in the original order the de-init waited forever for a DMA |

## Build

```sh
make KDIR=/path/to/kernel/build ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf-
# -> build/rknandw.ko (build/rknandw-s.ko with debug info stripped)
```

The board DT needs the Rockchip NAND controller node enabled (as in the
mainline RK322x device trees).

## Status

- Built and used on RK3229 TV boxes with Armbian kernels 7.2.8 and 7.3.6
  (`armhf`); loads at boot and survives `rmmod`/`insmod`.
- Only one NAND driver at a time (do not load mainline raw-NAND drivers on
  the same controller).

## License

GPL-2.0, as the Rockchip sources.
