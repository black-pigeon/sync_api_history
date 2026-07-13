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

#ifndef _XDMA_IOCALLS_POSIX_H_
#define _XDMA_IOCALLS_POSIX_H_

#include <linux/ioctl.h>


#define IOCTL_XDMA_PERF_V1 (1)
#define XDMA_ADDRMODE_MEMORY (0)
#define XDMA_ADDRMODE_FIXED (1)

/*
 * S means "Set" through a ptr,
 * T means "Tell" directly with the argument value
 * G means "Get": reply by setting through a pointer
 * Q means "Query": response is on the return value
 * X means "eXchange": switch G and S atomically
 * H means "sHift": switch T and Q atomically
 *
 * _IO(type,nr)		    no arguments
 * _IOR(type,nr,datatype)   read data from driver
 * _IOW(type,nr,datatype)   write data to driver
 * _IORW(type,nr,datatype)  read/write data
 *
 * _IOC_DIR(nr)		    returns direction
 * _IOC_TYPE(nr)	    returns magic
 * _IOC_NR(nr)		    returns number
 * _IOC_SIZE(nr)	    returns size
 */

struct xdma_performance_ioctl {
	/* IOCTL_XDMA_IOCTL_Vx */
	uint32_t version;
	uint32_t transfer_size;
	/* measurement */
	uint32_t stopped;
	uint32_t iterations;
	uint64_t clock_cycle_count;
	uint64_t data_cycle_count;
	uint64_t pending_count;
};

struct xdma_aperture_ioctl {
	uint64_t ep_addr;
	unsigned int aperture;
	unsigned long buffer;
	unsigned long len;
	int error;
	unsigned long done;
};

struct xdma_m300_c2h_ring_start {
	uint32_t version;
	uint32_t packet_bytes;
	uint32_t depth;
	uint32_t flags;
};

struct xdma_m300_c2h_ring_get {
	uint64_t buffer;
	uint32_t buffer_bytes;
	uint32_t timeout_ms;
	uint32_t bytes;
	uint32_t status;
	uint32_t index;
	uint32_t reserved;
	uint64_t sequence;
	uint64_t completed;
	uint64_t errors;
};

struct xdma_m300_c2h_ring_get_bulk {
	uint64_t buffer;
	uint32_t buffer_bytes;
	uint32_t packet_stride;
	uint32_t max_packets;
	uint32_t timeout_ms;
	uint32_t packets;
	uint32_t bytes;
	uint32_t status;
	uint64_t first_sequence;
	uint64_t completed;
	uint64_t errors;
};

struct xdma_m300_c2h_ring_get_payload_bulk {
	uint64_t buffer;
	uint32_t buffer_bytes;
	uint32_t payload_stride;
	uint32_t max_packets;
	uint32_t timeout_ms;
	uint32_t packets;
	uint32_t bytes;
	uint32_t status;
	uint64_t first_sequence;
	uint64_t first_timestamp;
	uint64_t completed;
	uint64_t errors;
};


/* IOCTL codes */

#define IOCTL_XDMA_PERF_START   _IOW('q', 1, struct xdma_performance_ioctl *)
#define IOCTL_XDMA_PERF_STOP    _IOW('q', 2, struct xdma_performance_ioctl *)
#define IOCTL_XDMA_PERF_GET     _IOR('q', 3, struct xdma_performance_ioctl *)
#define IOCTL_XDMA_ADDRMODE_SET _IOW('q', 4, int)
#define IOCTL_XDMA_ADDRMODE_GET _IOR('q', 5, int)
#define IOCTL_XDMA_ALIGN_GET    _IOR('q', 6, int)
#define IOCTL_XDMA_APERTURE_R   _IOW('q', 7, struct xdma_aperture_ioctl *)
#define IOCTL_XDMA_APERTURE_W   _IOW('q', 8, struct xdma_aperture_ioctl *)
#define IOCTL_XDMA_M300_C2H_RING_START _IOW('q', 20, struct xdma_m300_c2h_ring_start *)
#define IOCTL_XDMA_M300_C2H_RING_STOP  _IO('q', 21)
#define IOCTL_XDMA_M300_C2H_RING_GET   _IOWR('q', 22, struct xdma_m300_c2h_ring_get *)
#define IOCTL_XDMA_M300_C2H_RING_GET_BULK _IOWR('q', 23, struct xdma_m300_c2h_ring_get_bulk *)
#define IOCTL_XDMA_M300_C2H_RING_GET_PAYLOAD_BULK _IOWR('q', 24, struct xdma_m300_c2h_ring_get_payload_bulk *)
#define IOCTL_XDMA_M300_SYNC_TIMEOUT_SET _IOW('q', 25, uint32_t *)

#endif /* _XDMA_IOCALLS_POSIX_H_ */
