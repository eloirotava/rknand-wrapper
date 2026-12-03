/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Camada de compatibilidade: incluida a forca (-include) nos .c do vendor/
 * (drivers/rk_nand do Rockchip 6.1), para compilar sem editar o codigo da
 * Rockchip num kernel atual. Cada item diz que mudanca do kernel ele cobre.
 * O que macro nao resolve (assinaturas de open/release, gd->queue = NULL
 * antes do del_gendisk) esta em patches/.
 */
#ifndef RKNANDW_COMPAT_H
#define RKNANDW_COMPAT_H

#include <linux/version.h>
#include <linux/timer.h>
#include <linux/kthread.h>
#include <linux/blkdev.h>
#include <linux/blk-mq.h>
#include <linux/err.h>

/* 6.15/7.x: del_timer() virou timer_delete(). */
#if !defined(del_timer)
#define del_timer(t) timer_delete(t)
#endif

/* 5.17: complete_and_exit() virou kthread_complete_and_exit(). */
#define complete_and_exit(c, code) kthread_complete_and_exit((c), (code))

/* 5.15/6.0: o request nao guarda mais o disco; ele esta na fila. */
#define rq_disk q->disk

/* Flags que sairam: o merge virou padrao e todo disco usa devt estendido. */
#ifndef BLK_MQ_F_SHOULD_MERGE
#define BLK_MQ_F_SHOULD_MERGE 0
#endif
#define GENHD_FL_EXT_DEVT 0

/*
 * 5.19: QUEUE_FLAG_DISCARD saiu; o discard vale quando max_discard_sectors
 * > 0 (o driver tambem chama blk_queue_max_discard_sectors). O flag vira um
 * valor que blk_queue_flag_set ignora.
 */
#define QUEUE_FLAG_DISCARD (-1)
static inline void rknandw_queue_flag_set(int flag, struct request_queue *q)
{
	if (flag >= 0)
		blk_queue_flag_set(flag, q);
}
#define blk_queue_flag_set(f, q) rknandw_queue_flag_set((f), (q))

/* 6.9/6.10: os limites da fila mudam so por queue_limits_*_update(). */
static inline void rknandw_lim_hw(struct request_queue *q, unsigned int v)
{
	struct queue_limits lim = queue_limits_start_update(q);

	lim.max_hw_sectors = v;
	queue_limits_commit_update(q, &lim);
}
static inline void rknandw_lim_seg(struct request_queue *q, unsigned short v)
{
	struct queue_limits lim = queue_limits_start_update(q);

	lim.max_segments = v;
	queue_limits_commit_update(q, &lim);
}
static inline void rknandw_lim_discard(struct request_queue *q, unsigned int v)
{
	struct queue_limits lim = queue_limits_start_update(q);

	lim.max_hw_discard_sectors = v;
	queue_limits_commit_update(q, &lim);
}
#define blk_queue_max_hw_sectors(q, v)      rknandw_lim_hw((q), (v))
#define blk_queue_max_segments(q, v)        rknandw_lim_seg((q), (v))
#define blk_queue_max_discard_sectors(q, v) rknandw_lim_discard((q), (v))

/*
 * 5.x/6.x: fila e disco nasciam separados (blk_mq_init_sq_queue + alloc_disk
 * + gd->queue = q). Hoje o disco e criado sobre a fila. O driver tem uma
 * fila e um disco so: guardamos a fila criada para o alloc_disk seguinte.
 */
static struct request_queue *rknandw_fila;
static struct blk_mq_tag_set *rknandw_set;

static inline struct request_queue *
rknandw_init_sq_queue(struct blk_mq_tag_set *set, const struct blk_mq_ops *ops,
		      unsigned int depth, unsigned int flags)
{
	struct request_queue *q;
	int ret;

	memset(set, 0, sizeof(*set));
	set->ops = ops;
	set->nr_hw_queues = 1;
	set->nr_maps = 1;
	set->queue_depth = depth;
	set->numa_node = NUMA_NO_NODE;
	set->flags = flags;
	ret = blk_mq_alloc_tag_set(set);
	if (ret)
		return ERR_PTR(ret);
	q = blk_mq_alloc_queue(set, NULL, NULL);
	if (IS_ERR(q)) {
		blk_mq_free_tag_set(set);
		return q;
	}
	rknandw_fila = q;
	rknandw_set = set;
	return q;
}
#define blk_mq_init_sq_queue(set, ops, depth, flags) \
	rknandw_init_sq_queue((set), (ops), (depth), (flags))

static inline struct gendisk *rknandw_alloc_disk(int minors)
{
	static struct lock_class_key chave;
	struct gendisk *gd;

	if (!rknandw_fila)
		return NULL;
	gd = blk_mq_alloc_disk_for_queue(rknandw_fila, &chave);
	if (IS_ERR_OR_NULL(gd))
		return NULL;
	gd->minors = minors;
	return gd;
}
#define alloc_disk(minors) rknandw_alloc_disk(minors)

/* O disco foi criado sobre a fila: no fim, destroi a fila e o tag set. */
static inline void rknandw_cleanup_queue(struct request_queue *q)
{
	blk_mq_destroy_queue(q);
	blk_put_queue(q);
	if (rknandw_set)
		blk_mq_free_tag_set(rknandw_set);
	rknandw_fila = NULL;
	rknandw_set = NULL;
}
#define blk_cleanup_queue(q) rknandw_cleanup_queue(q)

/*
 * Placa (nao kernel): no RK322x das caixas o WP# do controlador aparece
 * ativo (FMCTL bit 8 em 0) na hora de gravar, e a gravacao falha. Antes de
 * cada transferencia de escrita, solta o WP, como o port rknand faz. So no
 * rk_nand_base.c (Kbuild define RKNANDW_BASE), onde g_nandc_info existe.
 */
#ifdef RKNANDW_BASE
#include <linux/io.h>
#include <linux/bits.h>
#include <linux/dma-mapping.h>
#define RKNANDW_FMCTL		0x00
#define RKNANDW_FMCTL_WP	BIT(8)
#undef dma_map_single
#define dma_map_single(d, p, s, dir) ({					\
	if ((dir) == DMA_TO_DEVICE && g_nandc_info[0].reg_base) {	\
		u32 __f = readl(g_nandc_info[0].reg_base + RKNANDW_FMCTL); \
		if (!(__f & RKNANDW_FMCTL_WP))				\
			writel(__f | RKNANDW_FMCTL_WP,			\
			       g_nandc_info[0].reg_base + RKNANDW_FMCTL); \
	}								\
	dma_map_single_attrs((d), (p), (s), (dir), 0);			\
})
#endif

#endif /* RKNANDW_COMPAT_H */
