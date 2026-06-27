#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <unistd.h>

#include "axi_dma_control.h"

#define DMA_TIMEOUT_S 1.0
#define TVAL_TO_SEC(tval) (((double)(tval).tv_sec) + (((double)(tval).tv_usec) / 1000000.0))

static int dma_ioctl(int fd, unsigned long request, int value, const char *name)
{
    int ret = ioctl(fd, request, value);

    if (ret < 0)
        fprintf(stderr, "%s failed: %s\n", name, strerror(errno));
    return ret;
}

int axi_dma_control_init(axi_dma_control *device, const char *node_path)
{
    int fd;
    int ret;

    memset(device, 0, sizeof(*device));
    device->fd = -1;

    fd = open(node_path, O_RDWR);
    if (fd < 0)
    {
        fprintf(stderr, "%s can not be opened: %s\n", node_path, strerror(errno));
        return -1;
    }

    device->fd = fd;

    ret = dma_ioctl(fd, IOCTL_MY_DMA_RESET, 1, "IOCTL_MY_DMA_RESET");
    ret |= dma_ioctl(fd, IOCTL_MY_DMA_SET_S2MM_TRANSFER_BLOCK_SIZE,
                     E100_DMA_BLOCK_SIZE_MAX,
                     "IOCTL_MY_DMA_SET_S2MM_TRANSFER_BLOCK_SIZE");
    ret |= dma_ioctl(fd, IOCTL_MY_DMA_SET_MM2S_TRANSFER_BLOCK_SIZE,
                     E100_DMA_BLOCK_SIZE_MAX,
                     "IOCTL_MY_DMA_SET_MM2S_TRANSFER_BLOCK_SIZE");
    ret |= dma_ioctl(fd, IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_S2MM, 1,
                     "IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_S2MM");
    ret |= dma_ioctl(fd, IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_MM2S, 1,
                     "IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_MM2S");
    ret |= dma_ioctl(fd, IOCTL_MY_DMA_ALLOCATE_COHERENT_MEMORY, 1,
                     "IOCTL_MY_DMA_ALLOCATE_COHERENT_MEMORY");
    if (ret < 0)
        goto fail;

    if (dma_ioctl(fd, IOCTL_MY_DMA_SET_S2MM_MMAP, 1,
                  "IOCTL_MY_DMA_SET_S2MM_MMAP") < 0)
        goto fail;
    if (dma_ioctl(fd, IOCLT_MY_DMA_SET_BUFFER_NO_MMAP, 0,
                  "IOCLT_MY_DMA_SET_BUFFER_NO_MMAP") < 0)
        goto fail;
    device->s2mm_buffers = mmap(NULL, E100_DMA_BLOCK_SIZE_MAX,
                                PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    (void)dma_ioctl(fd, IOCTL_MY_DMA_SET_S2MM_MMAP, 0,
                    "IOCTL_MY_DMA_SET_S2MM_MMAP");
    if (device->s2mm_buffers == MAP_FAILED)
    {
        device->s2mm_buffers = NULL;
        perror("mmap S2MM buffer");
        goto fail;
    }

    if (dma_ioctl(fd, IOCTL_MY_DMA_SET_MM2S_MMAP, 1,
                  "IOCTL_MY_DMA_SET_MM2S_MMAP") < 0)
        goto fail;
    if (dma_ioctl(fd, IOCLT_MY_DMA_SET_BUFFER_NO_MMAP, 0,
                  "IOCLT_MY_DMA_SET_BUFFER_NO_MMAP") < 0)
        goto fail;
    device->mm2s_buffers = mmap(NULL, E100_DMA_BLOCK_SIZE_MAX,
                                PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    (void)dma_ioctl(fd, IOCTL_MY_DMA_SET_MM2S_MMAP, 0,
                    "IOCTL_MY_DMA_SET_MM2S_MMAP");
    if (device->mm2s_buffers == MAP_FAILED)
    {
        device->mm2s_buffers = NULL;
        perror("mmap MM2S buffer");
        goto fail;
    }

    ret = dma_ioctl(fd, IOCTL_MY_DMA_RESET, 1, "IOCTL_MY_DMA_RESET");
    ret |= dma_ioctl(fd, IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_S2MM, 1,
                     "IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_S2MM");
    ret |= dma_ioctl(fd, IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_MM2S, 1,
                     "IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_MM2S");
    if (ret < 0)
        goto fail;

    device->s2mm_len = E100_DMA_BLOCK_SIZE_MAX;
    device->mm2s_len = E100_DMA_BLOCK_SIZE_MAX;
    return 0;

fail:
    axi_dma_control_exit(device);
    return -1;
}

void axi_dma_control_exit(axi_dma_control *device)
{
    if (!device)
        return;

    if (device->s2mm_buffers)
    {
        munmap((void *)device->s2mm_buffers, E100_DMA_BLOCK_SIZE_MAX);
        device->s2mm_buffers = NULL;
    }
    if (device->mm2s_buffers)
    {
        munmap((void *)device->mm2s_buffers, E100_DMA_BLOCK_SIZE_MAX);
        device->mm2s_buffers = NULL;
    }
    if (device->fd >= 0)
    {
        (void)ioctl(device->fd, IOCTL_MY_DMA_RELEASE_COHERENT_MEMORY, 1);
        close(device->fd);
        device->fd = -1;
    }
}

int axi_dma_control_reset(axi_dma_control *device)
{
    if (!device || device->fd < 0)
        return -1;
    return dma_ioctl(device->fd, IOCTL_MY_DMA_RESET, 1, "IOCTL_MY_DMA_RESET");
}

static int wait_dma_done(axi_dma_control *device, unsigned long status_ioctl,
                         int *status, const char *name)
{
    struct timeval start;
    struct timeval now;

    gettimeofday(&start, NULL);
    do
    {
        if (ioctl(device->fd, status_ioctl, status) < 0)
        {
            perror(name);
            return -1;
        }
        gettimeofday(&now, NULL);
        if ((TVAL_TO_SEC(now) - TVAL_TO_SEC(start)) > DMA_TIMEOUT_S)
        {
            fprintf(stderr, "%s timeout\n", name);
            return -1;
        }
    } while (*status);

    return 0;
}

int axi_dma_control_s2mm_transfer(axi_dma_control *device, uint32_t len)
{
    if (!device || device->fd < 0 || len == 0u || len > E100_DMA_BLOCK_SIZE_MAX)
        return -1;

    if (len != device->s2mm_len)
    {
        if (dma_ioctl(device->fd, IOCTL_MY_DMA_SET_S2MM_TRANSFER_BLOCK_SIZE,
                      (int)len,
                      "IOCTL_MY_DMA_SET_S2MM_TRANSFER_BLOCK_SIZE") < 0)
            return -1;
        device->s2mm_len = len;
    }

    if (dma_ioctl(device->fd, IOCTL_MY_DMA_START_S2MM, 1,
                  "IOCTL_MY_DMA_START_S2MM") < 0)
        return -1;

    return wait_dma_done(device, IOCTL_MY_DMA_GET_S2MM_STATUS,
                         &device->dma_s2mm_status,
                         "IOCTL_MY_DMA_GET_S2MM_STATUS");
}

int axi_dma_control_mm2s_transfer(axi_dma_control *device, uint32_t len)
{
    if (!device || device->fd < 0 || len == 0u || len > E100_DMA_BLOCK_SIZE_MAX)
        return -1;

    if (len != device->mm2s_len)
    {
        if (dma_ioctl(device->fd, IOCTL_MY_DMA_SET_MM2S_TRANSFER_BLOCK_SIZE,
                      (int)len,
                      "IOCTL_MY_DMA_SET_MM2S_TRANSFER_BLOCK_SIZE") < 0)
            return -1;
        device->mm2s_len = len;
    }

    if (dma_ioctl(device->fd, IOCTL_MY_DMA_START_MM2S, 1,
                  "IOCTL_MY_DMA_START_MM2S") < 0)
        return -1;

    return wait_dma_done(device, IOCTL_MY_DMA_GET_MM2S_STATUS,
                         &device->dma_mm2s_status,
                         "IOCTL_MY_DMA_GET_MM2S_STATUS");
}
