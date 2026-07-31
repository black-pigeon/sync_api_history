/*
 * This file is part of the Xilinx DMA IP Core driver for Linux
 *
 * Copyright (c) 2016-present,  Xilinx, Inc.
 * All rights reserved.
 *
 * This source code is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * The full GNU General Public License is included in this distribution in
 * the file called "COPYING".
 */

#define pr_fmt(fmt)     KBUILD_MODNAME ":%s: " fmt, __func__

#include <linux/types.h>
#include <asm/cacheflush.h>
#include <linux/slab.h>
#include <linux/aio.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/kthread.h>
#include <linux/version.h>
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 16, 0)
#include <linux/uio.h>
#endif
#include "libxdma_api.h"
#include "xdma_cdev.h"
#include "cdev_sgdma.h"
#include "xdma_thread.h"

/* Module Parameters */
unsigned int h2c_timeout = 10;
module_param(h2c_timeout, uint, 0644);
MODULE_PARM_DESC(h2c_timeout, "H2C sgdma timeout in seconds, default is 10 sec.");

unsigned int c2h_timeout = 10;
module_param(c2h_timeout, uint, 0644);
MODULE_PARM_DESC(c2h_timeout, "C2H sgdma timeout in seconds, default is 10 sec.");

extern struct kmem_cache *cdev_cache;
static void char_sgdma_unmap_user_buf(struct xdma_io_cb *cb, bool write);

#define M300_C2H_RING_VERSION	1
#define M300_C2H_RING_DEPTH_MAX	512
#define M300_C2H_RING_PKT_MAX	(1024 * 1024)

enum m300_c2h_slot_state {
	M300_C2H_SLOT_IDLE = 0,
	M300_C2H_SLOT_QUEUED = 1,
	M300_C2H_SLOT_READY = 2,
	M300_C2H_SLOT_ERROR = 3,
};

struct m300_c2h_ring;

struct m300_c2h_slot {
	struct m300_c2h_ring *ring;
	struct xdma_io_cb cb;
	void *data;
	dma_addr_t dma;
	struct sg_table sgt;
	u32 index;
	u32 bytes;
	int err;
	u64 sequence;
	enum m300_c2h_slot_state state;
};

struct m300_c2h_ring {
	struct xdma_dev *xdev;
	struct xdma_engine *engine;
	spinlock_t lock;
	wait_queue_head_t waitq;
	bool running;
	u32 packet_bytes;
	u32 depth;
	u32 consume_index;
	u32 in_flight;
	u64 completed;
	u64 errors;
	struct m300_c2h_slot *slots;
};

static u64 m300_load_le64(const u8 *p)
{
	return ((u64)p[0]) |
	       ((u64)p[1] << 8) |
	       ((u64)p[2] << 16) |
	       ((u64)p[3] << 24) |
	       ((u64)p[4] << 32) |
	       ((u64)p[5] << 40) |
	       ((u64)p[6] << 48) |
	       ((u64)p[7] << 56);
}

static void m300_c2h_slot_done(unsigned long cb_hndl, int err);

static int m300_c2h_submit_slot(struct m300_c2h_ring *ring,
				struct m300_c2h_slot *slot)
{
	struct scatterlist *sg;
	ssize_t rv;
	unsigned long flags;

	memset(&slot->cb, 0, sizeof(slot->cb));
	slot->cb.private = slot;
	slot->cb.len = ring->packet_bytes;
	slot->cb.write = false;
	slot->cb.io_done = m300_c2h_slot_done;
	slot->cb.sgt = slot->sgt;

	sg = slot->cb.sgt.sgl;
	sg_dma_address(sg) = slot->dma;
	sg_dma_len(sg) = ring->packet_bytes;
	sg->length = ring->packet_bytes;
	slot->cb.sgt.nents = 1;
	slot->cb.sgt.orig_nents = 1;

	spin_lock_irqsave(&ring->lock, flags);
	if (!ring->running) {
		spin_unlock_irqrestore(&ring->lock, flags);
		return -ESHUTDOWN;
	}
	slot->state = M300_C2H_SLOT_QUEUED;
	slot->bytes = 0;
	slot->err = 0;
	ring->in_flight++;
	spin_unlock_irqrestore(&ring->lock, flags);

	rv = xdma_xfer_submit_nowait(&slot->cb, ring->xdev,
				     ring->engine->channel, false, 0,
				     &slot->cb.sgt, true, c2h_timeout * 1000);
	if (rv != -EIOCBQUEUED) {
		spin_lock_irqsave(&ring->lock, flags);
		if (ring->in_flight)
			ring->in_flight--;
		slot->state = M300_C2H_SLOT_ERROR;
		slot->err = rv;
		ring->errors++;
		wake_up_all(&ring->waitq);
		spin_unlock_irqrestore(&ring->lock, flags);
		return rv < 0 ? rv : -EIO;
	}

	return 0;
}

static void m300_c2h_slot_done(unsigned long cb_hndl, int err)
{
	struct xdma_io_cb *cb = (struct xdma_io_cb *)cb_hndl;
	struct m300_c2h_slot *slot = (struct m300_c2h_slot *)cb->private;
	struct m300_c2h_ring *ring;
	ssize_t done = err;
	unsigned long flags;

	if (!slot || !slot->ring)
		return;

	ring = slot->ring;
	if (!err)
		done = xdma_xfer_completion(cb, ring->xdev,
					    ring->engine->channel, false, 0,
					    &cb->sgt, true,
					    c2h_timeout * 1000);
	cb->req = NULL;

	spin_lock_irqsave(&ring->lock, flags);
	if (ring->in_flight)
		ring->in_flight--;
	if (done > 0) {
		slot->bytes = min_t(u32, done, ring->packet_bytes);
		slot->sequence = ring->completed++;
		slot->err = 0;
		slot->state = M300_C2H_SLOT_READY;
	} else {
		slot->bytes = 0;
		slot->err = done < 0 ? done : -EIO;
		slot->state = M300_C2H_SLOT_ERROR;
		ring->errors++;
	}
	wake_up_all(&ring->waitq);
	spin_unlock_irqrestore(&ring->lock, flags);
}

static void m300_c2h_ring_free(struct m300_c2h_ring *ring)
{
	u32 i;

	if (!ring)
		return;

	for (i = 0; i < ring->depth; i++) {
		struct m300_c2h_slot *slot = &ring->slots[i];

		sg_free_table(&slot->sgt);
		if (slot->data)
			dma_free_coherent(&ring->xdev->pdev->dev,
					  ring->packet_bytes, slot->data,
					  slot->dma);
	}
	kfree(ring->slots);
	kfree(ring);
}

static int m300_c2h_ring_stop(struct xdma_engine *engine)
{
	struct m300_c2h_ring *ring;
	unsigned long flags;
	u32 in_flight;
	int rv;

	if (!engine || engine->channel >= XDMA_CHANNEL_NUM_MAX)
		return -EINVAL;

	ring = engine->m300_c2h_ring;
	if (!ring)
		return 0;

	spin_lock_irqsave(&ring->lock, flags);
	ring->running = false;
	wake_up_all(&ring->waitq);
	spin_unlock_irqrestore(&ring->lock, flags);

	/*
	 * Streaming C2H requests do not time out by themselves.  If RX has
	 * already stopped, waiting for FPGA data can therefore never drain the
	 * ring.  Stop the engine and cancel its queued asynchronous requests;
	 * each cancellation callback decrements ring->in_flight.
	 */
	rv = xdma_xfer_cancel_nowait_all(ring->xdev,
					 ring->engine->channel, false);
	if (rv < 0)
		return rv;

	rv = wait_event_timeout(ring->waitq, ring->in_flight == 0,
				msecs_to_jiffies(2000));
	spin_lock_irqsave(&ring->lock, flags);
	in_flight = ring->in_flight;
	spin_unlock_irqrestore(&ring->lock, flags);
	if (!rv && in_flight)
		return -EBUSY;

	engine->m300_c2h_ring = NULL;
	m300_c2h_ring_free(ring);
	return 0;
}

static int m300_c2h_ring_start(struct xdma_cdev *xcdev, unsigned long arg)
{
	struct xdma_m300_c2h_ring_start cfg;
	struct xdma_engine *engine = xcdev->engine;
	struct xdma_dev *xdev = xcdev->xdev;
	struct m300_c2h_ring *ring;
	u32 i;
	int rv;

	rv = copy_from_user(&cfg,
			    (struct xdma_m300_c2h_ring_start __user *)arg,
			    sizeof(cfg));
	if (rv)
		return -EFAULT;
	if (cfg.version != M300_C2H_RING_VERSION)
		return -EINVAL;
	if (!engine || !engine->streaming || engine->dir != DMA_FROM_DEVICE)
		return -EINVAL;
	if (engine->channel >= XDMA_CHANNEL_NUM_MAX)
		return -EINVAL;
	if (cfg.depth < 2 || cfg.depth > M300_C2H_RING_DEPTH_MAX)
		return -EINVAL;
	if (!cfg.packet_bytes || cfg.packet_bytes > M300_C2H_RING_PKT_MAX ||
	    (cfg.packet_bytes & 0x3f))
		return -EINVAL;
	if (engine->m300_c2h_ring) {
		rv = m300_c2h_ring_stop(engine);
		if (rv)
			return -EBUSY;
	}

	ring = kzalloc(sizeof(*ring), GFP_KERNEL);
	if (!ring)
		return -ENOMEM;
	ring->xdev = xdev;
	ring->engine = engine;
	ring->packet_bytes = cfg.packet_bytes;
	ring->depth = cfg.depth;
	spin_lock_init(&ring->lock);
	init_waitqueue_head(&ring->waitq);
	ring->slots = kcalloc(ring->depth, sizeof(*ring->slots), GFP_KERNEL);
	if (!ring->slots) {
		kfree(ring);
		return -ENOMEM;
	}

	for (i = 0; i < ring->depth; i++) {
		struct m300_c2h_slot *slot = &ring->slots[i];
		struct scatterlist *sg;

		slot->ring = ring;
		slot->index = i;
		slot->data = dma_alloc_coherent(&xdev->pdev->dev,
						ring->packet_bytes,
						&slot->dma, GFP_KERNEL);
		if (!slot->data) {
			m300_c2h_ring_free(ring);
			return -ENOMEM;
		}
		rv = sg_alloc_table(&slot->sgt, 1, GFP_KERNEL);
		if (rv) {
			m300_c2h_ring_free(ring);
			return rv;
		}
		sg = slot->sgt.sgl;
		sg_dma_address(sg) = slot->dma;
		sg_dma_len(sg) = ring->packet_bytes;
		sg->length = ring->packet_bytes;
		slot->state = M300_C2H_SLOT_IDLE;
	}

	ring->running = true;
	engine->m300_c2h_ring = ring;

	for (i = 0; i < ring->depth; i++) {
		rv = m300_c2h_submit_slot(ring, &ring->slots[i]);
		if (rv) {
			m300_c2h_ring_stop(engine);
			return rv;
		}
	}

	return 0;
}

static int m300_c2h_ring_get(struct xdma_cdev *xcdev, unsigned long arg)
{
	struct xdma_m300_c2h_ring_get get;
	struct xdma_engine *engine = xcdev->engine;
	struct m300_c2h_ring *ring;
	struct m300_c2h_slot *slot;
	unsigned long flags;
	u32 idx;
	int rv;
	bool requeue = false;

	if (!engine || engine->channel >= XDMA_CHANNEL_NUM_MAX)
		return -EINVAL;
	ring = engine->m300_c2h_ring;
	if (!ring)
		return -EINVAL;

	rv = copy_from_user(&get,
			    (struct xdma_m300_c2h_ring_get __user *)arg,
			    sizeof(get));
	if (rv)
		return -EFAULT;
	if (!get.buffer || get.buffer_bytes < ring->packet_bytes)
		return -EINVAL;

	rv = wait_event_timeout(ring->waitq, ({
			struct m300_c2h_slot *__s =
				&ring->slots[ring->consume_index];
			__s->state == M300_C2H_SLOT_READY ||
			__s->state == M300_C2H_SLOT_ERROR ||
			!ring->running;
		}), msecs_to_jiffies(get.timeout_ms ? get.timeout_ms : 1000));
	if (!rv)
		return -ETIMEDOUT;

	spin_lock_irqsave(&ring->lock, flags);
	idx = ring->consume_index;
	slot = &ring->slots[idx];
	if (slot->state == M300_C2H_SLOT_READY) {
		get.bytes = slot->bytes;
		get.status = 0;
		get.index = slot->index;
		get.sequence = slot->sequence;
		get.completed = ring->completed;
		get.errors = ring->errors;
	} else if (slot->state == M300_C2H_SLOT_ERROR) {
		get.bytes = 0;
		get.status = slot->err ? -slot->err : EIO;
		get.index = slot->index;
		get.sequence = slot->sequence;
		get.completed = ring->completed;
		get.errors = ring->errors;
		slot->state = M300_C2H_SLOT_IDLE;
		ring->consume_index = (ring->consume_index + 1) % ring->depth;
		spin_unlock_irqrestore(&ring->lock, flags);
		goto out_copy_desc;
	} else {
		spin_unlock_irqrestore(&ring->lock, flags);
		return -EAGAIN;
	}
	spin_unlock_irqrestore(&ring->lock, flags);

	if (copy_to_user((void __user *)(uintptr_t)get.buffer, slot->data,
			 get.bytes))
		return -EFAULT;

	spin_lock_irqsave(&ring->lock, flags);
	if (slot->state == M300_C2H_SLOT_READY) {
		slot->state = M300_C2H_SLOT_IDLE;
		ring->consume_index = (ring->consume_index + 1) % ring->depth;
		requeue = ring->running;
	}
	spin_unlock_irqrestore(&ring->lock, flags);

	if (requeue) {
		rv = m300_c2h_submit_slot(ring, slot);
		if (rv)
			return rv;
	}

out_copy_desc:
	if (copy_to_user((struct xdma_m300_c2h_ring_get __user *)arg, &get,
			 sizeof(get)))
		return -EFAULT;
	return get.status ? -EIO : 0;
}

static int m300_c2h_ring_get_bulk(struct xdma_cdev *xcdev, unsigned long arg)
{
	struct xdma_m300_c2h_ring_get_bulk get;
	struct xdma_engine *engine = xcdev->engine;
	struct m300_c2h_ring *ring;
	struct m300_c2h_slot *slot;
	unsigned long flags;
	u32 max_packets;
	u64 required_bytes;
	u32 copied = 0;
	int rv = 0;

	if (!engine || engine->channel >= XDMA_CHANNEL_NUM_MAX)
		return -EINVAL;
	ring = engine->m300_c2h_ring;
	if (!ring)
		return -EINVAL;

	rv = copy_from_user(&get,
			    (struct xdma_m300_c2h_ring_get_bulk __user *)arg,
			    sizeof(get));
	if (rv)
		return -EFAULT;

	if (!get.buffer || get.packet_stride < ring->packet_bytes)
		return -EINVAL;
	if (!get.max_packets)
		return -EINVAL;

	max_packets = min_t(u32, get.max_packets, ring->depth);
	required_bytes = (u64)get.packet_stride * max_packets;
	if ((u64)get.buffer_bytes < required_bytes)
		return -EINVAL;

	get.packets = 0;
	get.bytes = 0;
	get.status = 0;
	get.first_sequence = 0;
	get.completed = 0;
	get.errors = 0;
	rv = wait_event_timeout(ring->waitq, ({
			struct m300_c2h_slot *__s =
				&ring->slots[ring->consume_index];
			__s->state == M300_C2H_SLOT_READY ||
			__s->state == M300_C2H_SLOT_ERROR ||
			!ring->running;
		}), msecs_to_jiffies(get.timeout_ms ? get.timeout_ms : 1000));
	if (!rv)
		return -ETIMEDOUT;

	while (copied < max_packets) {
		u32 idx;
		u32 bytes;
		u64 sequence;
		bool requeue = false;
		int status = 0;

		spin_lock_irqsave(&ring->lock, flags);
		idx = ring->consume_index;
		slot = &ring->slots[idx];
		if (slot->state == M300_C2H_SLOT_READY) {
			bytes = slot->bytes;
			sequence = slot->sequence;
			if (!copied)
				get.first_sequence = sequence;
		} else if (slot->state == M300_C2H_SLOT_ERROR) {
			status = slot->err ? -slot->err : EIO;
			get.status = status;
			get.completed = ring->completed;
			get.errors = ring->errors;
			slot->state = M300_C2H_SLOT_IDLE;
			ring->consume_index = (ring->consume_index + 1) % ring->depth;
			spin_unlock_irqrestore(&ring->lock, flags);
			break;
		} else {
			get.completed = ring->completed;
			get.errors = ring->errors;
			spin_unlock_irqrestore(&ring->lock, flags);
			break;
		}
		spin_unlock_irqrestore(&ring->lock, flags);

		if (copy_to_user((void __user *)(uintptr_t)
				 (get.buffer + (u64)copied * get.packet_stride),
				 slot->data, bytes))
			return -EFAULT;

		spin_lock_irqsave(&ring->lock, flags);
		if (slot->state == M300_C2H_SLOT_READY) {
			slot->state = M300_C2H_SLOT_IDLE;
			ring->consume_index = (ring->consume_index + 1) % ring->depth;
			requeue = ring->running;
		}
		get.completed = ring->completed;
		get.errors = ring->errors;
		spin_unlock_irqrestore(&ring->lock, flags);

		copied++;
		get.packets = copied;
		get.bytes += bytes;

		if (requeue) {
			rv = m300_c2h_submit_slot(ring, slot);
			if (rv)
				return rv;
		}
	}

	if (!get.packets && !get.status)
		return -EAGAIN;

	if (copy_to_user((struct xdma_m300_c2h_ring_get_bulk __user *)arg,
			 &get, sizeof(get)))
		return -EFAULT;

	return get.status ? -EIO : 0;
}

static int m300_c2h_ring_get_payload_bulk(struct xdma_cdev *xcdev,
					  unsigned long arg)
{
	struct xdma_m300_c2h_ring_get_payload_bulk get;
	struct xdma_engine *engine = xcdev->engine;
	struct m300_c2h_ring *ring;
	struct m300_c2h_slot *slot;
	unsigned long flags;
	u32 max_packets;
	u32 payload_bytes;
	u64 required_bytes;
	u32 copied = 0;
	int rv = 0;

	if (!engine || engine->channel >= XDMA_CHANNEL_NUM_MAX)
		return -EINVAL;
	ring = engine->m300_c2h_ring;
	if (!ring)
		return -EINVAL;
	if (ring->packet_bytes <= 16)
		return -EINVAL;

	rv = copy_from_user(&get,
			    (struct xdma_m300_c2h_ring_get_payload_bulk __user *)arg,
			    sizeof(get));
	if (rv)
		return -EFAULT;

	payload_bytes = ring->packet_bytes - 16;
	if (!get.buffer || get.payload_stride < payload_bytes)
		return -EINVAL;
	if (!get.max_packets)
		return -EINVAL;

	max_packets = min_t(u32, get.max_packets, ring->depth);
	required_bytes = (u64)get.payload_stride * max_packets;
	if ((u64)get.buffer_bytes < required_bytes)
		return -EINVAL;

	get.packets = 0;
	get.bytes = 0;
	get.status = 0;
	get.first_sequence = 0;
	get.first_timestamp = 0;
	get.completed = 0;
	get.errors = 0;

	rv = wait_event_timeout(ring->waitq, ({
			struct m300_c2h_slot *__s =
				&ring->slots[ring->consume_index];
			__s->state == M300_C2H_SLOT_READY ||
			__s->state == M300_C2H_SLOT_ERROR ||
			!ring->running;
		}), msecs_to_jiffies(get.timeout_ms ? get.timeout_ms : 1000));
	if (!rv)
		return -ETIMEDOUT;

	while (copied < max_packets) {
		u32 bytes;
		bool requeue = false;

		spin_lock_irqsave(&ring->lock, flags);
		slot = &ring->slots[ring->consume_index];
		if (slot->state == M300_C2H_SLOT_READY) {
			bytes = slot->bytes > 16 ? slot->bytes - 16 : 0;
			if (!copied) {
				get.first_sequence = slot->sequence;
				get.first_timestamp =
					m300_load_le64((const u8 *)slot->data + 8);
			}
		} else if (slot->state == M300_C2H_SLOT_ERROR) {
			get.status = slot->err ? -slot->err : EIO;
			get.completed = ring->completed;
			get.errors = ring->errors;
			slot->state = M300_C2H_SLOT_IDLE;
			ring->consume_index = (ring->consume_index + 1) % ring->depth;
			spin_unlock_irqrestore(&ring->lock, flags);
			break;
		} else {
			get.completed = ring->completed;
			get.errors = ring->errors;
			spin_unlock_irqrestore(&ring->lock, flags);
			break;
		}
		spin_unlock_irqrestore(&ring->lock, flags);

		if (!bytes || bytes > payload_bytes)
			return -EIO;
		if (copy_to_user((void __user *)(uintptr_t)
				 (get.buffer + (u64)copied * get.payload_stride),
				 (const u8 *)slot->data + 16, bytes))
			return -EFAULT;

		spin_lock_irqsave(&ring->lock, flags);
		if (slot->state == M300_C2H_SLOT_READY) {
			slot->state = M300_C2H_SLOT_IDLE;
			ring->consume_index = (ring->consume_index + 1) % ring->depth;
			requeue = ring->running;
		}
		get.completed = ring->completed;
		get.errors = ring->errors;
		spin_unlock_irqrestore(&ring->lock, flags);

		copied++;
		get.packets = copied;
		get.bytes += bytes;

		if (requeue) {
			rv = m300_c2h_submit_slot(ring, slot);
			if (rv)
				return rv;
		}
	}

	if (!get.packets && !get.status)
		return -EAGAIN;

	if (copy_to_user((struct xdma_m300_c2h_ring_get_payload_bulk __user *)arg,
			 &get, sizeof(get)))
		return -EFAULT;

	return get.status ? -EIO : 0;
}


static void async_io_handler(unsigned long  cb_hndl, int err)
{
	struct xdma_cdev *xcdev;
	struct xdma_engine *engine;
	struct xdma_dev *xdev;
	struct xdma_io_cb *cb = (struct xdma_io_cb *)cb_hndl;
	struct cdev_async_io *caio = (struct cdev_async_io *)cb->private;
	ssize_t numbytes = 0;
	ssize_t res, res2;
	int lock_stat;
	int rv;

	if (caio == NULL) {
		pr_err("Invalid work struct\n");
		return;
	}

	xcdev = (struct xdma_cdev *)caio->iocb->ki_filp->private_data;
	rv = xcdev_check(__func__, xcdev, 1);
	if (rv < 0)
		return;

	/* Safeguarding for cancel requests */
	lock_stat = spin_trylock(&caio->lock);
	if (!lock_stat) {
		pr_err("caio lock not acquired\n");
		goto skip_dev_lock;
	}

	if (false != caio->cancel) {
		pr_err("skipping aio\n");
		goto skip_tran;
	}

	engine = xcdev->engine;
	xdev = xcdev->xdev;

	if (!err)
		numbytes = xdma_xfer_completion((void *)cb, xdev,
				engine->channel, cb->write, cb->ep_addr,
				&cb->sgt, 0, 
				cb->write ? h2c_timeout * 1000 :
					    c2h_timeout * 1000);

	char_sgdma_unmap_user_buf(cb, cb->write);

	caio->res2 |= (err < 0) ? err : 0;
	if (caio->res2)
		caio->err_cnt++;

	caio->cmpl_cnt++;
	caio->res += numbytes;

	if (caio->cmpl_cnt == caio->req_cnt) {
		res = caio->res;
		res2 = caio->res2;
#if defined(RHEL_RELEASE_CODE)
    #if (RHEL_RELEASE_CODE >= RHEL_RELEASE_VERSION(9, 4))
                caio->iocb->ki_complete(caio->iocb, caio->err_cnt ? res2 : res);
    #elif LINUX_VERSION_CODE >= KERNEL_VERSION(5, 16, 0)
                caio->iocb->ki_complete(caio->iocb, caio->err_cnt ? res2 : res);
    #elif LINUX_VERSION_CODE >= KERNEL_VERSION(4, 1, 0)
                caio->iocb->ki_complete(caio->iocb, res, res2);
    #else
                aio_complete(caio->iocb, res, res2);
    #endif
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(5, 16, 0)
		caio->iocb->ki_complete(caio->iocb, caio->err_cnt ? res2 : res);
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(4, 1, 0)
		caio->iocb->ki_complete(caio->iocb, res, res2);
#else
		aio_complete(caio->iocb, res, res2);
#endif
skip_tran:
		spin_unlock(&caio->lock);
		kmem_cache_free(cdev_cache, caio);
		kfree(cb);
		return;
	} 
	spin_unlock(&caio->lock);
	return;

skip_dev_lock:
#if defined(RHEL_RELEASE_CODE)
    #if (RHEL_RELEASE_CODE >= RHEL_RELEASE_VERSION(9, 4))
        caio->iocb->ki_complete(caio->iocb, caio->err_cnt ? res2 : res);
    #elif LINUX_VERSION_CODE >= KERNEL_VERSION(5, 16, 0)
        caio->iocb->ki_complete(caio->iocb, -EBUSY);
    #elif LINUX_VERSION_CODE >= KERNEL_VERSION(4, 1, 0)
        caio->iocb->ki_complete(caio->iocb, numbytes, -EBUSY);
    #else
        aio_complete(caio->iocb, numbytes, -EBUSY);
    #endif
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(5, 16, 0)
	caio->iocb->ki_complete(caio->iocb, -EBUSY);
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(4, 1, 0)
	caio->iocb->ki_complete(caio->iocb, numbytes, -EBUSY);
#else
	aio_complete(caio->iocb, numbytes, -EBUSY);
#endif
	kmem_cache_free(cdev_cache, caio);
}


/*
 * character device file operations for SG DMA engine
 */
static loff_t char_sgdma_llseek(struct file *file, loff_t off, int whence)
{
	loff_t newpos = 0;

	switch (whence) {
	case 0: /* SEEK_SET */
		newpos = off;
		break;
	case 1: /* SEEK_CUR */
		newpos = file->f_pos + off;
		break;
	case 2: /* SEEK_END, @TODO should work from end of address space */
		newpos = UINT_MAX + off;
		break;
	default: /* can't happen */
		return -EINVAL;
	}
	if (newpos < 0)
		return -EINVAL;
	file->f_pos = newpos;
	dbg_fops("%s: pos=%lld\n", __func__, (signed long long)newpos);

#if 0
	pr_err("0x%p, off %lld, whence %d -> pos %lld.\n",
		file, (signed long long)off, whence, (signed long long)off);
#endif

	return newpos;
}

/* char_sgdma_read_write() -- Read from or write to the device
 *
 * @buf userspace buffer
 * @count number of bytes in the userspace buffer
 * @pos byte-address in device
 * @dir_to_device If !0, a write to the device is performed
 *
 * Iterate over the userspace buffer, taking at most 255 * PAGE_SIZE bytes for
 * each DMA transfer.
 *
 * For each transfer, get the user pages, build a sglist, map, build a
 * descriptor table. submit the transfer. wait for the interrupt handler
 * to wake us on completion.
 */

static int check_transfer_align(struct xdma_engine *engine,
	const char __user *buf, size_t count, loff_t pos, int sync)
{
	if (!engine) {
		pr_err("Invalid DMA engine\n");
		return -EINVAL;
	}

	/* AXI ST or AXI MM non-incremental addressing mode? */
	if (engine->non_incr_addr) {
		int buf_lsb = (int)((uintptr_t)buf) & (engine->addr_align - 1);
		size_t len_lsb = count & ((size_t)engine->len_granularity - 1);
		int pos_lsb = (int)pos & (engine->addr_align - 1);

		dbg_tfr("AXI ST or MM non-incremental\n");
		dbg_tfr("buf_lsb = %d, pos_lsb = %d, len_lsb = %ld\n", buf_lsb,
			pos_lsb, len_lsb);

		if (buf_lsb != 0) {
			dbg_tfr("FAIL: non-aligned buffer address %p\n", buf);
			return -EINVAL;
		}

		if ((pos_lsb != 0) && (sync)) {
			dbg_tfr("FAIL: non-aligned AXI MM FPGA addr 0x%llx\n",
				(unsigned long long)pos);
			return -EINVAL;
		}

		if (len_lsb != 0) {
			dbg_tfr("FAIL: len %d is not a multiple of %d\n",
				(int)count,
				(int)engine->len_granularity);
			return -EINVAL;
		}
		/* AXI MM incremental addressing mode */
	} else {
		int buf_lsb = (int)((uintptr_t)buf) & (engine->addr_align - 1);
		int pos_lsb = (int)pos & (engine->addr_align - 1);

		if (buf_lsb != pos_lsb) {
			dbg_tfr("FAIL: Misalignment error\n");
			dbg_tfr("host addr %p, FPGA addr 0x%llx\n", buf, pos);
			return -EINVAL;
		}
	}

	return 0;
}

/*
 * Map a user memory range into a scatterlist
 * Returns the number of scatterlist entries used or -errno on error.
 */
static inline void xdma_io_cb_release(struct xdma_io_cb *cb)
{
	int i;

	for (i = 0; i < cb->pages_nr; i++)
		put_page(cb->pages[i]);

	sg_free_table(&cb->sgt);
	kfree(cb->pages);

	memset(cb, 0, sizeof(*cb));
}

static void char_sgdma_unmap_user_buf(struct xdma_io_cb *cb, bool write)
{
	int i;

	sg_free_table(&cb->sgt);

	if (!cb->pages || !cb->pages_nr)
		return;

	for (i = 0; i < cb->pages_nr; i++) {
		if (cb->pages[i]) {
			if (!write)
				set_page_dirty_lock(cb->pages[i]);
			put_page(cb->pages[i]);
		} else
			break;
	}

	if (i != cb->pages_nr)
		pr_info("sgl pages %d/%u.\n", i, cb->pages_nr);

	kfree(cb->pages);
	cb->pages = NULL;
}

static int char_sgdma_map_user_buf_to_sgl(struct xdma_io_cb *cb, bool write)
{
	struct sg_table *sgt = &cb->sgt;
	unsigned long len = cb->len;
	void __user *buf = cb->buf;
	struct scatterlist *sg;
	unsigned int pages_nr = (((unsigned long)buf + len + PAGE_SIZE - 1) -
				 ((unsigned long)buf & PAGE_MASK))
				>> PAGE_SHIFT;
	int i;
	int rv;

	if (pages_nr == 0)
		return -EINVAL;

	if (sg_alloc_table(sgt, pages_nr, GFP_KERNEL)) {
		pr_err("sgl OOM.\n");
		return -ENOMEM;
	}

	cb->pages = kcalloc(pages_nr, sizeof(struct page *), GFP_KERNEL);
	if (!cb->pages) {
		pr_err("pages OOM.\n");
		rv = -ENOMEM;
		goto err_out;
	}

	rv = get_user_pages_fast((unsigned long)buf, pages_nr, 1/* write */,
				cb->pages);
	/* No pages were pinned */
	if (rv < 0) {
		pr_err("unable to pin down %u user pages, %d.\n",
			pages_nr, rv);
		goto err_out;
	}
	/* Less pages pinned than wanted */
	if (rv != pages_nr) {
		pr_err("unable to pin down all %u user pages, %d.\n",
			pages_nr, rv);
		cb->pages_nr = rv;
		rv = -EFAULT;
		goto err_out;
	}

	for (i = 1; i < pages_nr; i++) {
		if (cb->pages[i - 1] == cb->pages[i]) {
			pr_err("duplicate pages, %d, %d.\n",
				i - 1, i);
			rv = -EFAULT;
			cb->pages_nr = pages_nr;
			goto err_out;
		}
	}

	sg = sgt->sgl;
	for (i = 0; i < pages_nr; i++, sg = sg_next(sg)) {
		unsigned int offset = offset_in_page(buf);
		unsigned int nbytes =
			min_t(unsigned int, PAGE_SIZE - offset, len);

		flush_dcache_page(cb->pages[i]);
		sg_set_page(sg, cb->pages[i], nbytes, offset);

		buf += nbytes;
		len -= nbytes;
	}

	if (len) {
		pr_err("Invalid user buffer length. Cannot map to sgl\n");
		return -EINVAL;
	}
	cb->pages_nr = pages_nr;
	return 0;

err_out:
	char_sgdma_unmap_user_buf(cb, write);

	return rv;
}

static ssize_t char_sgdma_read_write(struct file *file, const char __user *buf,
		size_t count, loff_t *pos, bool write)
{
	int rv;
	ssize_t res = 0;
	struct xdma_cdev *xcdev = (struct xdma_cdev *)file->private_data;
	struct xdma_dev *xdev;
	struct xdma_engine *engine;
	struct xdma_io_cb cb;

	rv = xcdev_check(__func__, xcdev, 1);
	if (rv < 0)
		return rv;
	xdev = xcdev->xdev;
	engine = xcdev->engine;

	dbg_tfr("file 0x%p, priv 0x%p, buf 0x%p,%llu, pos %llu, W %d, %s.\n",
		file, file->private_data, buf, (u64)count, (u64)*pos, write,
		engine->name);

	if ((write && engine->dir != DMA_TO_DEVICE) ||
	    (!write && engine->dir != DMA_FROM_DEVICE)) {
		pr_err("r/w mismatch. W %d, dir %d.\n",
			write, engine->dir);
		return -EINVAL;
	}

	rv = check_transfer_align(engine, buf, count, *pos, 1);
	if (rv) {
		pr_info("Invalid transfer alignment detected\n");
		return rv;
	}

	memset(&cb, 0, sizeof(struct xdma_io_cb));
	cb.buf = (char __user *)buf;
	cb.len = count;
	cb.ep_addr = (u64)*pos;
	cb.write = write;
	rv = char_sgdma_map_user_buf_to_sgl(&cb, write);
	if (rv < 0)
		return rv;

	res = xdma_xfer_submit(xdev, engine->channel, write, *pos, &cb.sgt,
				0, write ? h2c_timeout * 1000 :
					   (engine->m300_sync_timeout_ms ?
					    engine->m300_sync_timeout_ms : c2h_timeout * 1000));

	char_sgdma_unmap_user_buf(&cb, write);

	return res;
}


static ssize_t char_sgdma_write(struct file *file, const char __user *buf,
		size_t count, loff_t *pos)
{
	return char_sgdma_read_write(file, buf, count, pos, 1);
}

static ssize_t char_sgdma_read(struct file *file, char __user *buf,
				size_t count, loff_t *pos)
{
	return char_sgdma_read_write(file, buf, count, pos, 0);
}

static ssize_t cdev_aio_write(struct kiocb *iocb, const struct iovec *io,
				unsigned long count, loff_t pos)
{
	struct xdma_cdev *xcdev = (struct xdma_cdev *)
					iocb->ki_filp->private_data;
	struct cdev_async_io *caio;
	struct xdma_engine *engine;
	struct xdma_dev *xdev;
	int rv;
	unsigned long i;

	if (!xcdev) {
		pr_info("file 0x%p, xcdev NULL, %llu, pos %llu, W %d.\n",
			iocb->ki_filp, (u64)count, (u64)pos, 1);
		return -EINVAL;
	}

	engine = xcdev->engine;
	xdev = xcdev->xdev;

	if (engine->dir != DMA_TO_DEVICE) {
		pr_err("r/w mismatch. WRITE, dir %d.\n",
			engine->dir);
		return -EINVAL;
	}

	caio = kmem_cache_alloc(cdev_cache, GFP_KERNEL);
	memset(caio, 0, sizeof(struct cdev_async_io));

	caio->cb = kzalloc(count * (sizeof(struct xdma_io_cb)), GFP_KERNEL);

	spin_lock_init(&caio->lock);
	iocb->private = caio;
	caio->iocb = iocb;
	caio->write = true;
	caio->cancel = false;
	caio->req_cnt = count;

	for (i = 0; i < count; i++) {

		memset(&(caio->cb[i]), 0, sizeof(struct xdma_io_cb));

		caio->cb[i].buf = io[i].iov_base;
		caio->cb[i].len = io[i].iov_len;
		caio->cb[i].ep_addr = (u64)pos;
		caio->cb[i].write = true;
		caio->cb[i].private = caio;
		caio->cb[i].io_done = async_io_handler;
		rv = check_transfer_align(engine, caio->cb[i].buf,
					caio->cb[i].len, pos, 1);
		if (rv) {
			pr_info("Invalid transfer alignment detected\n");
			kmem_cache_free(cdev_cache, caio);
			return rv;
		}

		rv = char_sgdma_map_user_buf_to_sgl(&caio->cb[i], true);
		if (rv < 0)
			return rv;

		rv = xdma_xfer_submit_nowait((void *)&caio->cb[i], xdev,
					engine->channel, caio->cb[i].write,
					caio->cb[i].ep_addr, &caio->cb[i].sgt,
					0, h2c_timeout * 1000);
	}

	if (engine->cmplthp)
		xdma_kthread_wakeup(engine->cmplthp);

	return -EIOCBQUEUED;
}

static ssize_t cdev_aio_read(struct kiocb *iocb, const struct iovec *io,
				unsigned long count, loff_t pos)
{

	struct xdma_cdev *xcdev = (struct xdma_cdev *)
					iocb->ki_filp->private_data;
	struct cdev_async_io *caio;
	struct xdma_engine *engine;
	struct xdma_dev *xdev;
	int rv;
	unsigned long i;

	if (!xcdev) {
		pr_info("file 0x%p, xcdev NULL, %llu, pos %llu, W %d.\n",
			iocb->ki_filp, (u64)count, (u64)pos, 1);
		return -EINVAL;
	}

	engine = xcdev->engine;
	xdev = xcdev->xdev;

	if (engine->dir != DMA_FROM_DEVICE) {
		pr_err("r/w mismatch. READ, dir %d.\n",
			engine->dir);
		return -EINVAL;
	}

	caio = kmem_cache_alloc(cdev_cache, GFP_KERNEL);
	memset(caio, 0, sizeof(struct cdev_async_io));

	caio->cb = kzalloc(count * (sizeof(struct xdma_io_cb)), GFP_KERNEL);

	spin_lock_init(&caio->lock);
	iocb->private = caio;
	caio->iocb = iocb;
	caio->write = false;
	caio->cancel = false;
	caio->req_cnt = count;

	for (i = 0; i < count; i++) {

		memset(&(caio->cb[i]), 0, sizeof(struct xdma_io_cb));

		caio->cb[i].buf = io[i].iov_base;
		caio->cb[i].len = io[i].iov_len;
		caio->cb[i].ep_addr = (u64)pos;
		caio->cb[i].write = false;
		caio->cb[i].private = caio;
		caio->cb[i].io_done = async_io_handler;

		rv = check_transfer_align(engine, caio->cb[i].buf,
					caio->cb[i].len, pos, 1);
		if (rv) {
			pr_info("Invalid transfer alignment detected\n");
			kmem_cache_free(cdev_cache, caio);
			return rv;
		}

		rv = char_sgdma_map_user_buf_to_sgl(&caio->cb[i], false);
		if (rv < 0)
			return rv;

		rv = xdma_xfer_submit_nowait((void *)&caio->cb[i], xdev,
					engine->channel, caio->cb[i].write,
					caio->cb[i].ep_addr, &caio->cb[i].sgt,
					0, c2h_timeout * 1000);
	}

	if (engine->cmplthp)
		xdma_kthread_wakeup(engine->cmplthp);

	return -EIOCBQUEUED;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 16, 0)
static ssize_t cdev_write_iter(struct kiocb *iocb, struct iov_iter *io)
{
#if defined(RHEL_RELEASE_CODE)
        #if (RHEL_RELEASE_CODE >= RHEL_RELEASE_VERSION(9, 4))
            return cdev_aio_write(iocb, iter_iov(io), io->nr_segs, io->iov_offset);
        #else
            return cdev_aio_write(iocb, io->iov, io->nr_segs, io->iov_offset);
        #endif
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
        return cdev_aio_write(iocb, iter_iov(io), io->nr_segs, io->iov_offset);
#else
	return cdev_aio_write(iocb, io->iov, io->nr_segs, io->iov_offset);
#endif
}

static ssize_t cdev_read_iter(struct kiocb *iocb, struct iov_iter *io)
{
#if defined(RHEL_RELEASE_CODE)
        #if (RHEL_RELEASE_CODE >= RHEL_RELEASE_VERSION(9, 4))
            return cdev_aio_read(iocb, iter_iov(io), io->nr_segs, io->iov_offset);
        #else
            return cdev_aio_read(iocb, io->iov, io->nr_segs, io->iov_offset);
        #endif
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
        return cdev_aio_read(iocb, iter_iov(io), io->nr_segs, io->iov_offset);
#else
        return cdev_aio_read(iocb, io->iov, io->nr_segs, io->iov_offset);
#endif
}
#endif


static int ioctl_do_perf_start(struct xdma_engine *engine, unsigned long arg)
{
	int rv;
	struct xdma_dev *xdev;

	if (!engine) {
		pr_err("Invalid DMA engine\n");
		return -EINVAL;
	}

	xdev = engine->xdev;
	if (!xdev) {
		pr_err("Invalid xdev\n");
		return -EINVAL;
	}

	/* performance measurement already running on this engine? */
	if (engine->xdma_perf) {
		dbg_perf("IOCTL_XDMA_PERF_START failed!\n");
		dbg_perf("Perf measurement already seems to be running!\n");
		return -EBUSY;
	}
	engine->xdma_perf = kzalloc(sizeof(struct xdma_performance_ioctl),
		GFP_KERNEL);

	if (!engine->xdma_perf)
		return -ENOMEM;

	rv = copy_from_user(engine->xdma_perf,
		(struct xdma_performance_ioctl __user *)arg,
		sizeof(struct xdma_performance_ioctl));

	if (rv < 0) {
		dbg_perf("Failed to copy from user space 0x%lx\n", arg);
		return -EINVAL;
	}
	if (engine->xdma_perf->version != IOCTL_XDMA_PERF_V1) {
		dbg_perf("Unsupported IOCTL version %d\n",
			engine->xdma_perf->version);
		return -EINVAL;
	}

	enable_perf(engine);
	dbg_perf("transfer_size = %d\n", engine->xdma_perf->transfer_size);
	/* initialize wait queue */
#if HAS_SWAKE_UP
	init_swait_queue_head(&engine->xdma_perf_wq);
#else
	init_waitqueue_head(&engine->xdma_perf_wq);
#endif
	rv = xdma_performance_submit(xdev, engine);
	if (rv < 0)
		pr_err("Failed to submit dma performance\n");
	return rv;
}

static int ioctl_do_perf_stop(struct xdma_engine *engine, unsigned long arg)
{
	struct xdma_transfer *transfer = NULL;
	int rv;

	if (!engine) {
		pr_err("Invalid DMA engine\n");
		return -EINVAL;
	}

	dbg_perf("IOCTL_XDMA_PERF_STOP\n");

	/* no performance measurement running on this engine? */
	if (!engine->xdma_perf) {
		dbg_perf("No measurement in progress\n");
		return -EINVAL;
	}

	/* stop measurement */
	transfer = engine_cyclic_stop(engine);
	if (!transfer) {
		pr_err("Failed to stop cyclic transfer\n");
		return -EINVAL;
	}
	dbg_perf("Waiting for measurement to stop\n");

	get_perf_stats(engine);

	rv = copy_to_user((void __user *)arg, engine->xdma_perf,
			sizeof(struct xdma_performance_ioctl));
	if (rv) {
		dbg_perf("Error copying result to user\n");
		return rv;
	}

	kfree(transfer);

	kfree(engine->xdma_perf);
	engine->xdma_perf = NULL;

	return 0;
}

static int ioctl_do_perf_get(struct xdma_engine *engine, unsigned long arg)
{
	int rc;

	if (!engine) {
		pr_err("Invalid DMA engine\n");
		return -EINVAL;
	}

	dbg_perf("IOCTL_XDMA_PERF_GET\n");

	if (engine->xdma_perf) {
		get_perf_stats(engine);

		rc = copy_to_user((void __user *)arg, engine->xdma_perf,
			sizeof(struct xdma_performance_ioctl));
		if (rc) {
			dbg_perf("Error copying result to user\n");
			return rc;
		}
	} else {
		dbg_perf("engine->xdma_perf == NULL?\n");
		return -EPROTO;
	}

	return 0;
}

static int ioctl_do_addrmode_set(struct xdma_engine *engine, unsigned long arg)
{
	return engine_addrmode_set(engine, arg);
}

static int ioctl_do_addrmode_get(struct xdma_engine *engine, unsigned long arg)
{
	int rv;
	unsigned long src;

	if (!engine) {
		pr_err("Invalid DMA engine\n");
		return -EINVAL;
	}
	src = !!engine->non_incr_addr;

	dbg_perf("IOCTL_XDMA_ADDRMODE_GET\n");
	rv = put_user(src, (int __user *)arg);

	return rv;
}

static int ioctl_do_align_get(struct xdma_engine *engine, unsigned long arg)
{
	if (!engine) {
		pr_err("Invalid DMA engine\n");
		return -EINVAL;
	}

	dbg_perf("IOCTL_XDMA_ALIGN_GET\n");
	return put_user(engine->addr_align, (int __user *)arg);
}


static int ioctl_do_aperture_dma(struct xdma_engine *engine, unsigned long arg,
				bool write)
{
	struct xdma_aperture_ioctl io;
	struct xdma_io_cb cb;
	ssize_t res;
	int rv;

	rv = copy_from_user(&io, (struct xdma_aperture_ioctl __user *)arg,
				sizeof(struct xdma_aperture_ioctl));
	if (rv < 0) {
		dbg_tfr("%s failed to copy from user space 0x%lx\n",
			engine->name, arg);
		return -EINVAL;
	}

	dbg_tfr("%s, W %d, buf 0x%lx,%lu, ep %llu, aperture %u.\n",
		engine->name, write, io.buffer, io.len, io.ep_addr,
		io.aperture);

	if ((write && engine->dir != DMA_TO_DEVICE) ||
	    (!write && engine->dir != DMA_FROM_DEVICE)) {
		pr_err("r/w mismatch. W %d, dir %d.\n", write, engine->dir);
		return -EINVAL;
	}

	rv = check_transfer_align(engine, (char *)io.buffer, io.len,
				io.ep_addr, 1);
	if (rv) {
		pr_info("Invalid transfer alignment detected\n");
		return rv;
	}

	memset(&cb, 0, sizeof(struct xdma_io_cb));
	cb.buf = (char __user *)io.buffer;
	cb.len = io.len;
	cb.ep_addr = io.ep_addr;
	cb.write = write;
	rv = char_sgdma_map_user_buf_to_sgl(&cb, write);
	if (rv < 0)
		return rv;

	io.error = 0;
	res = xdma_xfer_aperture(engine, write, io.ep_addr, io.aperture,
				&cb.sgt, 0, write ? h2c_timeout * 1000 :
						c2h_timeout * 1000);

	char_sgdma_unmap_user_buf(&cb, write);
	if (res < 0)
		io.error = res;
	else
		io.done = res;

	rv = copy_to_user((struct xdma_aperture_ioctl __user *)arg, &io,
				sizeof(struct xdma_aperture_ioctl));
	if (rv < 0) {
		dbg_tfr("%s failed to copy to user space 0x%lx, %ld\n",
			engine->name, arg, res);
		return -EINVAL;
	}

	return io.error;
}
	
static long char_sgdma_ioctl(struct file *file, unsigned int cmd,
		unsigned long arg)
{
	struct xdma_cdev *xcdev = (struct xdma_cdev *)file->private_data;
	struct xdma_dev *xdev;
	struct xdma_engine *engine;

	int rv = 0;

	rv = xcdev_check(__func__, xcdev, 1);
	if (rv < 0)
		return rv;

	xdev = xcdev->xdev;
	engine = xcdev->engine;

	switch (cmd) {
	case IOCTL_XDMA_PERF_START:
		rv = ioctl_do_perf_start(engine, arg);
		break;
	case IOCTL_XDMA_PERF_STOP:
		rv = ioctl_do_perf_stop(engine, arg);
		break;
	case IOCTL_XDMA_PERF_GET:
		rv = ioctl_do_perf_get(engine, arg);
		break;
	case IOCTL_XDMA_ADDRMODE_SET:
		rv = ioctl_do_addrmode_set(engine, arg);
		break;
	case IOCTL_XDMA_ADDRMODE_GET:
		rv = ioctl_do_addrmode_get(engine, arg);
		break;
	case IOCTL_XDMA_ALIGN_GET:
		rv = ioctl_do_align_get(engine, arg);
		break;
	case IOCTL_XDMA_APERTURE_R:
		rv = ioctl_do_aperture_dma(engine, arg, 0);
		break;
	case IOCTL_XDMA_APERTURE_W:
		rv = ioctl_do_aperture_dma(engine, arg, 1);
		break;
	case IOCTL_XDMA_M300_C2H_RING_START:
		rv = m300_c2h_ring_start(xcdev, arg);
		break;
	case IOCTL_XDMA_M300_C2H_RING_STOP:
		rv = m300_c2h_ring_stop(engine);
		break;
	case IOCTL_XDMA_M300_C2H_RING_GET:
		rv = m300_c2h_ring_get(xcdev, arg);
		break;
	case IOCTL_XDMA_M300_C2H_RING_GET_BULK:
		rv = m300_c2h_ring_get_bulk(xcdev, arg);
		break;
	case IOCTL_XDMA_M300_C2H_RING_GET_PAYLOAD_BULK:
		rv = m300_c2h_ring_get_payload_bulk(xcdev, arg);
		break;
	case IOCTL_XDMA_M300_SYNC_TIMEOUT_SET: {
		u32 timeout_ms;
		if (engine->dir != DMA_FROM_DEVICE) {
			rv = -EINVAL;
			break;
		}
		if (copy_from_user(&timeout_ms, (u32 __user *)arg,
				   sizeof(timeout_ms))) {
			rv = -EFAULT;
			break;
		}
		if (!timeout_ms || timeout_ms > 60000) {
			rv = -EINVAL;
			break;
		}
		engine->m300_sync_timeout_ms = timeout_ms;
		break;
	}
	default:
		dbg_perf("Unsupported operation\n");
		rv = -EINVAL;
		break;
	}

	return rv;
}

static int char_sgdma_open(struct inode *inode, struct file *file)
{
	struct xdma_cdev *xcdev;
	struct xdma_engine *engine;

	char_open(inode, file);

	xcdev = (struct xdma_cdev *)file->private_data;
	engine = xcdev->engine;

	if (engine->streaming && engine->dir == DMA_FROM_DEVICE) {
		if (engine->device_open == 1)
			return -EBUSY;
		engine->device_open = 1;

		engine->eop_flush = (file->f_flags & O_TRUNC) ? 1 : 0;
		engine->m300_sync_timeout_ms = 0;
	}

	return 0;
}

static int char_sgdma_close(struct inode *inode, struct file *file)
{
	struct xdma_cdev *xcdev = (struct xdma_cdev *)file->private_data;
	struct xdma_engine *engine;
	int rv;

	rv = xcdev_check(__func__, xcdev, 1);
	if (rv < 0)
		return rv;

	engine = xcdev->engine;

	if (engine->streaming && engine->dir == DMA_FROM_DEVICE) {
		m300_c2h_ring_stop(engine);
		engine->m300_sync_timeout_ms = 0;
		engine->device_open = 0;
	}

	return 0;
}
static const struct file_operations sgdma_fops = {
	.owner = THIS_MODULE,
	.open = char_sgdma_open,
	.release = char_sgdma_close,
	.write = char_sgdma_write,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 16, 0)
	.write_iter = cdev_write_iter,
#else
	.aio_write = cdev_aio_write,
#endif
	.read = char_sgdma_read,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 16, 0)
	.read_iter = cdev_read_iter,
#else
	.aio_read = cdev_aio_read,
#endif
	.unlocked_ioctl = char_sgdma_ioctl,
	.llseek = char_sgdma_llseek,
};

void cdev_sgdma_init(struct xdma_cdev *xcdev)
{
	cdev_init(&xcdev->cdev, &sgdma_fops);
}
