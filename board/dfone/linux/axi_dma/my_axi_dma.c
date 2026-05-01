/* sadri - March - 01 - 2021 - updated the request_irq calls so that proper entries appear at /proc/interrupts */ 
/* sadri - March - 01 - 2021 - updated compatible list in of_device_id to match what vivado 2020.2 puts out */ 
/* sadri - april - 15 - 2020 - updated */ 
/* sadri - march - 08 - 2020 - created */

/* this is a kernel level driver to control the axi dma. it enables both read and write channels. */

/* author: Mohammad S. Sadri - mamsadegh@gmail.com */

/* distribution of this source code is forbidden without direct permission of author */ 
/* The GPL statement in MODULE_LICENSE is only for the build system to not to complain */ 

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/ioport.h>
#include <linux/interrupt.h>
#include <linux/fcntl.h>
#include <linux/init.h>
#include <linux/poll.h>
#include <linux/proc_fs.h>
#include <linux/mutex.h>
#include <linux/sysctl.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/uaccess.h>
#include <linux/dma-mapping.h>
#include <linux/err.h>

#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/of_platform.h>

#include "my_axi_dma_driver.h"

/* Standard module information, edit as appropriate */
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chaochen Wei");
MODULE_DESCRIPTION("my-axi-dma - loadable module for xilinx axi dma enabling both read and write channels");

//#define PRINT_ISR_DEBUG_MESSAGES 1

/************************************************************************************
 * 
 * main device instruct 
 * 
 * ***********************************************************************************/

struct my_axi_dma_local {
	int irq_mm2s;
	int irq_s2mm;
	unsigned long mem_start;
	unsigned long mem_end;
	void __iomem *base_addr;
	
	dma_addr_t dma_buffer_physical_address_mm2s[DRIVER_DMA_NUMBER_OF_BUFFERS_MM2S];
	void * dma_buffer_virtual_address_mm2s[DRIVER_DMA_NUMBER_OF_BUFFERS_MM2S];
	
	dma_addr_t dma_buffer_physical_address_s2mm[DRIVER_DMA_NUMBER_OF_BUFFERS_S2MM];
	void * dma_buffer_virtual_address_s2mm[DRIVER_DMA_NUMBER_OF_BUFFERS_S2MM];
	
	struct device *dev;
	struct cdev cdev;	/* Char device structure */
	dev_t devt;
	struct class *driver_class;
	char driver_name[32];
	char irq_name_s2mm[32];
	char irq_name_mm2s[32];
	
	unsigned int s2mm_pointer; 				// buffer pointer for s2mm transfers 
	unsigned int mm2s_pointer;				// buffer pointer for mm2s transfers

	unsigned int s2mm_busy;					// stream to memory map busy
	unsigned int mm2s_busy;					// memory map to stream busy
	
	unsigned int total_blocks_to_s2mm; 			// total number of blocks to transfer in each s2mm transfer task
	unsigned int total_blocks_to_mm2s; 			// total number of blocks to transfer in each mm2s transfer task
	
	unsigned int driver_dma_size_of_s2mm_one_buffer; 		// size of one transfer buffer. max value is 4 mbytes
	unsigned int driver_dma_size_of_mm2s_one_buffer; 		// size of one transfer buffer. max value is 4 mbytes
	
	unsigned int set_s2mm_mmap; 				// when 1, do mmap for s2mm buffers 
	unsigned int set_mm2s_mmap;				// when 1, do mmap for mm2s buffers
	unsigned int set_buffer_no_mmap; 			// which buffer number mmap should use for mapping?
	
	unsigned int dma_device_number; 			// device number for dma.
	unsigned int print_isr_messages;			// should we do debug printks when any of the 2 interrups happen?
	unsigned int number_of_buffers_mm2s; 			// total number of buffers that we allocate from dram memory to mm2s channel 
	unsigned int number_of_buffers_s2mm;			// total number of buffers that we allocate from dram memory to s2mm channel 
};

//static struct class *driver_class;
static int probe_counter = 0; 

/************************************************************************************
 * 
 * write 
 * 
 * ***********************************************************************************/

static ssize_t my_dma_driver_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)  {
	return count;
}

/************************************************************************************
 * 
 * read
 * 
 * ***********************************************************************************/

static ssize_t my_dma_driver_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)  {
	return count;
}

/************************************************************************************
 * 
 * open
 * 
 * ***********************************************************************************/

static int my_dma_driver_open(struct inode *inode, struct file *file)  {
	
	struct my_axi_dma_local *lp;
	
	// printk ("my-axi-dma : my_dma_driver_open \n");
	
	lp = container_of(inode->i_cdev, struct my_axi_dma_local, cdev);
	
	file->private_data = lp;
	
	return 0; 
}

/************************************************************************************
 * 
 * release 
 * 
 * ***********************************************************************************/

static int my_dma_driver_release(struct inode *inode, struct file *file)  {
	// 
	return 0;
}

/************************************************************************************
 * 
 * ioctl 
 * 
 * ***********************************************************************************/

static long my_dma_driver_ioctl(struct file *filep, unsigned int cmd, unsigned long arg)  {
	
	struct my_axi_dma_local *lp = filep->private_data;
	int buffer_counter = 0; 
 	unsigned int tmpVal; 

	switch (cmd) {
		case IOCTL_MY_DMA_SET_S2MM_TRANSFER_BLOCK_SIZE:
			lp->driver_dma_size_of_s2mm_one_buffer = arg; 
			// printk ("my_dma_driver_ioctl: set buffer size to %d\n", lp->driver_dma_size_of_one_buffer );
			break; 

		case IOCTL_MY_DMA_SET_MM2S_TRANSFER_BLOCK_SIZE:
			lp->driver_dma_size_of_mm2s_one_buffer = arg; 
			// printk ("my_dma_driver_ioctl: set buffer size to %d\n", lp->driver_dma_size_of_one_buffer );
			break; 
		
		case IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_MM2S:		// set how many buffers to allocate in memory 
			if ( arg > DRIVER_DMA_NUMBER_OF_BUFFERS_MM2S )  {
				printk ("my_dma_driver_ioctl: set number of MM2S buffers. Value is bigger than max possible. setting number of mm2s buffers to %d\n", DRIVER_DMA_NUMBER_OF_BUFFERS_MM2S );
				tmpVal = DRIVER_DMA_NUMBER_OF_BUFFERS_MM2S;
			}
			else {
				//printk ("my_dma_driver_ioctl: set number of MM2S buffers to allocate to %d\n", arg ); 
				tmpVal = arg; 
			}
			
			lp->number_of_buffers_mm2s = tmpVal; 
			
			break; 
		
		case IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_S2MM:		// set how many buffers to allocate in memory 
			if ( arg > DRIVER_DMA_NUMBER_OF_BUFFERS_S2MM )  {
				printk ("my_dma_driver_ioctl: set number of S2MM buffers. Value is bigger than max possible. setting number of S2MM buffers to %d\n", DRIVER_DMA_NUMBER_OF_BUFFERS_S2MM );
				tmpVal = DRIVER_DMA_NUMBER_OF_BUFFERS_S2MM;
			}
			else {
				//printk ("my_dma_driver_ioctl: set number of S2MM buffers to allocate to %d\n", arg );
				tmpVal = arg;
			}
			
			lp->number_of_buffers_s2mm = tmpVal; 
			
			break; 
		
		case IOCTL_MY_DMA_ALLOCATE_COHERENT_MEMORY:
			
			printk ("my_dma_driver_ioctl: running mem allocation...\n");
			
			/* allocate DMA buffers in DRAM memory */
			/* allocate mm2s buffer */
			for ( buffer_counter = 0; buffer_counter < lp->number_of_buffers_mm2s; buffer_counter++ )  {
				lp->dma_buffer_virtual_address_mm2s[buffer_counter] = dma_alloc_coherent ( lp->dev ,lp->driver_dma_size_of_mm2s_one_buffer , &lp->dma_buffer_physical_address_mm2s[buffer_counter] , GFP_KERNEL ); 
				
				if (!lp->dma_buffer_virtual_address_mm2s[buffer_counter])
					return -ENOMEM;

				printk(KERN_ALERT"my_dma_driver_ioctl: my-axi-dma mm2s buffer %d physical address: %pad, virtual address: %p\n",
					buffer_counter, 
					&lp->dma_buffer_physical_address_mm2s[buffer_counter],
					lp->dma_buffer_virtual_address_mm2s[buffer_counter] ); 
			}
			
			/* allocate s2mm buffer */ 
			for ( buffer_counter = 0; buffer_counter < lp->number_of_buffers_s2mm; buffer_counter++ )  {
				lp->dma_buffer_virtual_address_s2mm[buffer_counter] = dma_alloc_coherent ( lp->dev, lp->driver_dma_size_of_s2mm_one_buffer , &lp->dma_buffer_physical_address_s2mm[buffer_counter] , GFP_KERNEL ); 
				
				if (!lp->dma_buffer_virtual_address_s2mm[buffer_counter])
					return -ENOMEM;

				printk (KERN_ALERT"my_dma_driver_ioctl: my-axi-dma s2mm buffer %d physical address: %pad, virtual address: %p\n",
					buffer_counter,
					&lp->dma_buffer_physical_address_s2mm[buffer_counter],
					lp->dma_buffer_virtual_address_s2mm[buffer_counter]
				);
			}
			break; 
		
		case IOCTL_MY_DMA_RELEASE_COHERENT_MEMORY:
			
			printk ("my_dma_driver_ioctl: running mem free...\n");

			for ( buffer_counter = 0; buffer_counter < lp->number_of_buffers_mm2s; buffer_counter++ )  {
				 dma_free_coherent ( lp->dev ,lp->driver_dma_size_of_mm2s_one_buffer , lp->dma_buffer_virtual_address_mm2s[buffer_counter], lp->dma_buffer_physical_address_mm2s[buffer_counter] ); 
			}
			
			/* allocate s2mm buffer */ 
			for ( buffer_counter = 0; buffer_counter < lp->number_of_buffers_s2mm; buffer_counter++ )  {
				dma_free_coherent ( lp->dev, lp->driver_dma_size_of_s2mm_one_buffer , lp->dma_buffer_virtual_address_s2mm[buffer_counter] , lp->dma_buffer_physical_address_s2mm[buffer_counter] ); 
			}
			
			printk ("my_dma_driver_ioctl: mem free done!\n");
			break; 
		
		case IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_MM2S:		// set how many blocks to transfer in each dma task (how many times to serve the interrupt)
			lp->total_blocks_to_mm2s = arg; 
			break;
		
		case IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_S2MM:		// set how many blocks to transfer in each dma task (how many times to serve the interrupt)
			lp->total_blocks_to_s2mm = arg; 
			break; 
		
		case IOCTL_MY_DMA_START_S2MM:
			
			lp->s2mm_pointer = 0; 
			
			iowrite32 ( 0, lp->base_addr + S2MM_DEST_ADDRESS_MSB ); 
			iowrite32 ( lp->dma_buffer_physical_address_s2mm[lp->s2mm_pointer] , lp->base_addr + S2MM_DEST_ADDRESS_LSB );
			iowrite32 ( lp->driver_dma_size_of_s2mm_one_buffer, lp->base_addr + S2MM_LENGTH );
			lp->s2mm_busy = 1;

		break;
		
		case IOCTL_MY_DMA_START_MM2S:
			
			lp->mm2s_pointer = 0;
			
			//printk ( "my_dma_driver_ioctl: starting mm2s transfer length: %x source address: %x \n", lp->driver_dma_size_of_one_buffer, lp->dma_buffer_physical_address_mm2s[lp->mm2s_pointer] ); 
			
			iowrite32 ( 0, lp->base_addr + MM2S_SOURCE_ADDRESS_MSB ); 
			iowrite32 ( lp->dma_buffer_physical_address_mm2s[lp->mm2s_pointer], lp->base_addr + MM2S_SOURCE_ADDRESS_LSB );
			iowrite32 ( lp->driver_dma_size_of_mm2s_one_buffer, lp->base_addr + MM2S_LENGTH );
			lp->mm2s_busy = 1;

		break; 
		
		case IOCTL_MY_DMA_GET_S2MM_POINTER:
			tmpVal = lp->s2mm_pointer;
			__put_user ( tmpVal , (unsigned int __user *)arg);
			// printk ( "my_dma_driver_ioctl: s2mm_pointer is pointing to buffer no. %d \n", lp->s2mm_pointer ); 
		break; 

		case IOCTL_MY_DMA_GET_S2MM_STATUS:
			tmpVal = lp->s2mm_busy;
			__put_user ( tmpVal , (unsigned int __user *)arg);
		break;

		case IOCTL_MY_DMA_GET_MM2S_STATUS:
			tmpVal = lp->mm2s_busy;
			__put_user ( tmpVal , (unsigned int __user *)arg);
		break;
		
		case IOCTL_MY_DMA_GET_MM2S_POINTER:
			tmpVal = lp->mm2s_pointer;
			__put_user ( tmpVal , (unsigned int __user *)arg);
			// printk ( "my_dma_driver_ioctl: mm2s_pointer is pointing to buffer no. %d \n", lp->mm2s_pointer ); 
		break;
		
		case IOCTL_MY_DMA_SET_S2MM_MMAP:
			lp->set_s2mm_mmap = arg;
		break; 
		
		case IOCTL_MY_DMA_SET_MM2S_MMAP:
			lp->set_mm2s_mmap = arg; 
		break; 
		
		case IOCLT_MY_DMA_SET_BUFFER_NO_MMAP:
			lp->set_buffer_no_mmap = arg;
		break; 
		
		case IOCTL_MY_DMA_DISABLE_ISR_MESSAGES:
			lp->print_isr_messages = 0; 
		break; 
		
		case IOCTL_MY_DMA_DUMP_REGS: 
			printk ( "my_dma_driver_ioctl: mm2s cr: %x\n", ioread32(lp->base_addr + MM2S_DMA_CR) ); 
			printk ( "my_dma_driver_ioctl: mm2s status: %x\n", ioread32(lp->base_addr + MM2S_DMA_SR) ); 
			printk ( "my_dma_driver_ioctl: mm2s addr lsb: %x\n", ioread32(lp->base_addr + MM2S_SOURCE_ADDRESS_LSB) ); 
			printk ( "my_dma_driver_ioctl: mm2s addr msb: %x\n", ioread32(lp->base_addr + MM2S_SOURCE_ADDRESS_MSB) ); 
			printk ( "my_dma_driver_ioctl: mm2s length: %x\n", ioread32(lp->base_addr + MM2S_LENGTH )); 
			
			printk ( "my_dma_driver_ioctl: s2mm cr: %x\n", ioread32(lp->base_addr + S2MM_DMA_CR) ); 
			printk ( "my_dma_driver_ioctl: s2mm status: %x\n", ioread32(lp->base_addr + S2MM_DMA_SR) ); 
			printk ( "my_dma_driver_ioctl: s2mm addr lsb: %x\n", ioread32(lp->base_addr + S2MM_DEST_ADDRESS_LSB) ); 
			printk ( "my_dma_driver_ioctl: s2mm addr msb: %x\n", ioread32(lp->base_addr + S2MM_DEST_ADDRESS_MSB) ); 
			printk ( "my_dma_driver_ioctl: s2mm length: %x\n", ioread32(lp->base_addr + S2MM_LENGTH )); 
		break; 
	
		case IOCTL_MY_DMA_RESET:

			/* put both of the mm2s and s2mm channels in reset. */
			iowrite32 ( 0x4 , lp->base_addr  + S2MM_DMA_CR );
			iowrite32 ( 0x4 , lp->base_addr  + MM2S_DMA_CR );
			
			printk ("my_dma_driver_ioctl: dma reset is done! \n"); 
			printk ("my_dma_driver_ioctl: mm2s cr: %x\n", ioread32(lp->base_addr + MM2S_DMA_CR) ); 
			printk ("my_dma_driver_ioctl: s2mm cr: %x\n", ioread32(lp->base_addr + S2MM_DMA_CR) ); 
			
			/* setup s2mm channel */
			tmpVal = ioread32 ( lp->base_addr + S2MM_DMA_CR ); 
			tmpVal = tmpVal | 0x1001;
			iowrite32  ( tmpVal, lp->base_addr  + S2MM_DMA_CR );
			
			/* double check if the value is set */
			tmpVal = ioread32 ( lp->base_addr  + S2MM_DMA_CR ); 
			// printk ("my_dma_driver_ioctl: value for dma config reg for s2mm is %x\n", tmpVal ); 
			
			/* setup mm2s channel */
			tmpVal = ioread32 ( lp->base_addr + MM2S_DMA_CR ); 
			tmpVal = tmpVal | 0x1001; 
			iowrite32 ( tmpVal, lp->base_addr + MM2S_DMA_CR ); 
					
			/* double check if the value is set */
			tmpVal = ioread32 ( lp->base_addr + MM2S_DMA_CR ); 
					
			// printk ("my_dma_driver_ioctl: value for dma config reg for mm2s is %x\n", tmpVal ); 
			
		break;
		default:
			printk ("my-axi-dma : ioctl default case! should never happen!\n" );
		break;
	}
	return 0;
}

/************************************************************************************
 * 
 * mmap 
 * 
 * ***********************************************************************************/
static int my_dma_driver_mmap (struct file * filep, struct vm_area_struct * vma)  {

	int result = 0; 
	dma_addr_t dma_handle = 0;
	void *cpu_addr = NULL;
	size_t size = 0;
	size_t max_size = 0;
	
	struct my_axi_dma_local *lp = filep->private_data;
	
 	// printk ( KERN_INFO "%s:%i mmap routine.\n", __FUNCTION__, __LINE__ ); 
	
	size = vma->vm_end - vma->vm_start;

	if ( size > DRIVER_DMA_SIZE_OF_ONE_BUFFER )  {
		printk ( KERN_INFO "%s:%i requested mmap region size is bigger dma buffer. requested=%zu, max buffer=%x\n", 
			__FUNCTION__, 
			__LINE__ , 
			size,
			DRIVER_DMA_SIZE_OF_ONE_BUFFER );
		return -1;
	}
	
	if ( lp->set_s2mm_mmap ) {
		if ( lp->set_buffer_no_mmap >= lp->number_of_buffers_s2mm )
			return -EINVAL;
		dma_handle = lp->dma_buffer_physical_address_s2mm[lp->set_buffer_no_mmap];
		cpu_addr = lp->dma_buffer_virtual_address_s2mm[lp->set_buffer_no_mmap];
		max_size = lp->driver_dma_size_of_s2mm_one_buffer;
	}
	else if ( lp->set_mm2s_mmap ) {
		if ( lp->set_buffer_no_mmap >= lp->number_of_buffers_mm2s )
			return -EINVAL;
		dma_handle = lp->dma_buffer_physical_address_mm2s[lp->set_buffer_no_mmap];
		cpu_addr = lp->dma_buffer_virtual_address_mm2s[lp->set_buffer_no_mmap];
		max_size = lp->driver_dma_size_of_mm2s_one_buffer;
	}
	else {
		printk ("my-axi-dma-driver : mmap, either one of mm2s or s2mm should have been selected in user level app before running mmap. \n");
		return -EINVAL;
	}

	if ( !cpu_addr || size > max_size )
		return -EINVAL;

	result = dma_mmap_coherent(lp->dev, vma, cpu_addr, dma_handle, size);
	
	if( result != 0 ){
		printk( KERN_INFO "%s:%i mmap failed.\n", __FUNCTION__, __LINE__);
		return -1;
	}

 	printk( KERN_INFO "%s:%i mmap done!, virt %lx, phys %pad\n", __FUNCTION__, __LINE__,
 	vma->vm_start, &dma_handle );

	return 0;
}

/************************************************************************************
 * 
 * file operations 
 * 
 * ***********************************************************************************/
static const struct file_operations driver_fops = {
	.owner = THIS_MODULE,
	.write 		= my_dma_driver_write,
	.read 		= my_dma_driver_read,
	.open 		= my_dma_driver_open,
	.release 	= my_dma_driver_release,
	.unlocked_ioctl = my_dma_driver_ioctl, 
	.mmap 		= my_dma_driver_mmap,
};

/************************************************************************************
 * 
 * my_axi_dma_irq_mm2s
 * 
 * ***********************************************************************************/

static irqreturn_t my_axi_dma_irq_mm2s(int irq, void *lp)
{
	struct my_axi_dma_local *lp_in_function = lp;
	
	/* clear interrupt */
	iowrite32 ( 0x1000, lp_in_function->base_addr + MM2S_DMA_SR );
	
	
	if ( lp_in_function->print_isr_messages )
		printk ( KERN_DEFAULT "%s:%i dma %d received mm2s interrupt. current mm2s pointer: %d \n", __FUNCTION__, __LINE__, lp_in_function->dma_device_number, lp_in_function->mm2s_pointer ); 
	
	/* mm2s is read from memory. update the read pointer */ 
	// if ( lp_in_function->mm2s_pointer == (lp_in_function->number_of_buffers_mm2s-1) )
	// 	lp_in_function->mm2s_pointer = 0; 
	// else 
	// 	lp_in_function->mm2s_pointer = lp_in_function->mm2s_pointer + 1; 
	
	// /* determine if you should start a new mm2s operation. */ 
	// lp_in_function->total_blocks_to_mm2s = lp_in_function->total_blocks_to_mm2s - 1; 
	
	// if ( lp_in_function->total_blocks_to_mm2s > 0 ) {
		
	// 	/* start the next dma block transfer */ 
	// 	iowrite32 ( lp_in_function->dma_buffer_physical_address_mm2s[lp_in_function->mm2s_pointer], lp_in_function->base_addr + MM2S_SOURCE_ADDRESS_LSB );
	// 	iowrite32 ( lp_in_function->driver_dma_size_of_mm2s_one_buffer, lp_in_function->base_addr + MM2S_LENGTH );
		
	// }

	lp_in_function->mm2s_busy = 0;
		
	return IRQ_HANDLED;
}

/************************************************************************************
 * 
 * my_axi_dma_irq_s2mm
 * 
 * ***********************************************************************************/

static irqreturn_t my_axi_dma_irq_s2mm(int irq, void *lp)
{
	struct my_axi_dma_local *lp_in_function = lp;
	
	/* clear interrupt */ 
	iowrite32 ( 0x1000, lp_in_function->base_addr + S2MM_DMA_SR );
	
	
	if ( lp_in_function->print_isr_messages )
		printk ( KERN_DEFAULT "%s:%i dma %d received s2mm interrupt. current s2mm pointer: %d\n", __FUNCTION__, __LINE__, lp_in_function->dma_device_number, lp_in_function->s2mm_pointer ); 
	
	/* update the write pointer */ 
	// if ( lp_in_function->s2mm_pointer == (lp_in_function->number_of_buffers_s2mm-1) )
	// 	lp_in_function->s2mm_pointer = 0; 
	// else 
	// 	lp_in_function->s2mm_pointer = lp_in_function->s2mm_pointer + 1;
	
	// /* check if we need to transfer more blocks, start a new transfer if yes. */ 
	// lp_in_function->total_blocks_to_s2mm = lp_in_function->total_blocks_to_s2mm - 1; 
	
	// if ( lp_in_function->total_blocks_to_s2mm > 0 )  {
		
	// 	iowrite32 ( lp_in_function->dma_buffer_physical_address_s2mm[lp_in_function->s2mm_pointer] , lp_in_function->base_addr + S2MM_DEST_ADDRESS_LSB );
	// 	iowrite32 ( lp_in_function->driver_dma_size_of_s2mm_one_buffer, lp_in_function->base_addr + S2MM_LENGTH );

	// }
	
	lp_in_function->s2mm_busy = 0;

	return IRQ_HANDLED;
}


/************************************************************************************
 * 
 * my_axi_dma_probe
 * 
 * ***********************************************************************************/

static int my_axi_dma_probe(struct platform_device *pdev)
{
	struct resource *r_irq_0, *r_irq_1; /* Interrupt resources */
	struct resource *r_mem; /* IO mem resources */
	struct device *dev = &pdev->dev;

	struct my_axi_dma_local *lp = NULL;
	int r_irq_1_exists = 0; 
	
	int rc = 0;
	
	dev_t devt;
	int retval = 0;

	/* Get iospace for the device */
	r_mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!r_mem) {
		printk ("my_axi_dma_probe: invalid address...\n");
		return -ENODEV;
	}
	
	lp = (struct my_axi_dma_local *) kzalloc(sizeof(struct my_axi_dma_local), GFP_KERNEL);
	if (!lp) {
		printk ("my_axi_dma_probe: Cound not allocate my-axi-dma device\n");
		return -ENOMEM;
	}
	dev_set_drvdata(dev, lp);
	snprintf(lp->driver_name, sizeof(lp->driver_name), "%s_%d", DRIVER_NAME, probe_counter);
	snprintf(lp->irq_name_s2mm, sizeof(lp->irq_name_s2mm), "%s_%d_s2mm", DRIVER_NAME, probe_counter);
	snprintf(lp->irq_name_mm2s, sizeof(lp->irq_name_mm2s), "%s_%d_mm2s", DRIVER_NAME, probe_counter);

	printk ("******************* my_axi_dma_probe: driver name: %s probing ******************* \n", lp->driver_name );

	rc = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(32));
	if (rc) {
		printk ("my_axi_dma_probe: failed to set 32-bit DMA mask: %d\n", rc);
		goto error1;
	}

	lp->mem_start = r_mem->start;
	lp->mem_end = r_mem->end;

	if (!request_mem_region(lp->mem_start,
				lp->mem_end - lp->mem_start + 1,
				lp->driver_name)) {
		printk ("my_axi_dma_probe: Couldn't lock memory region at %p\n",
			(void *)lp->mem_start);
		rc = -EBUSY;
		goto error1;
	}

	lp->base_addr = ioremap(lp->mem_start, lp->mem_end - lp->mem_start + 1);
	if (!lp->base_addr) {
		printk ("my_axi_dma_probe: Could not allocate iomem\n");
		rc = -EIO;
		goto error2;
	}

	/* Get IRQ for the device */
	lp->irq_mm2s = 0; 
	lp->irq_s2mm = 0; 

	r_irq_0 = platform_get_resource(pdev, IORESOURCE_IRQ, 0);
	r_irq_1 = platform_get_resource(pdev, IORESOURCE_IRQ, 1);
	
	/* check s2mm, second irq resource on device tree */ 
	if (!r_irq_1) {
		printk ("my_axi_dma_probe: no IRQ 1 found. either there is no irq or only one dma channel is enabled.\n");
	}
	else {
		lp->irq_s2mm = r_irq_1->start;

		rc = request_irq(lp->irq_s2mm, my_axi_dma_irq_s2mm, 0, lp->irq_name_s2mm, lp);

		if (rc) {
			printk ("my_axi_dma_probe: testmodule: Could not allocate interrupt %d.\n",
				lp->irq_s2mm);
			goto error3;
		}
		
		r_irq_1_exists = 1;
	}
	
	/* first irq resource, when dma has two irqs, this is mm2s, when only one, this is s2mm */
	if (!r_irq_0) {
		printk ("my_axi_dma_probe: no IRQ found\n");
		printk ("my_axi_dma_probe: my-axi-dma at %pa mapped to %p\n",
			&lp->mem_start,
			lp->base_addr);
		rc = -ENODEV;
		goto error3;
	}
	
	if ( r_irq_1_exists == 0 ) {
		lp->irq_s2mm = r_irq_0->start;
		rc = request_irq(lp->irq_s2mm, &my_axi_dma_irq_s2mm, 0, lp->irq_name_s2mm, lp);
	}
	else {
		lp->irq_mm2s = r_irq_0->start;
		rc = request_irq(lp->irq_mm2s, &my_axi_dma_irq_mm2s, 0, lp->irq_name_mm2s, lp);
	}
	
	if (rc) {
		printk ("my_axi_dma_probe: testmodule: Could not allocate interrupt %d.\n",
			lp->irq_mm2s);
		goto error3;
	}

	printk ("my_axi_dma_probe: my-axi-dma at %pa mapped to %p, irq_mm2s=%d, irq_s2mm=%d\n",
		&lp->mem_start,
		lp->base_addr,
		lp->irq_mm2s,
		lp->irq_s2mm
		);
		
	/* register character device */
	
	printk ("my-axi-dma-driver-probe: register character device...\n");
	
	// devt = MKDEV(DRIVER_MAJOR, DRIVER_MINOR + 0);
	retval = alloc_chrdev_region ( &devt, 0, 1, lp->driver_name );
	if (retval) {
		printk ("my_axi_dma_probe: alloc_chrdev_region() failed\n");
		rc = retval;
		goto error3;
	}
	
	lp->devt = devt;
	
	cdev_init(&lp->cdev, &driver_fops);
	
	lp->cdev.owner = THIS_MODULE;
	
	retval = cdev_add(&lp->cdev, devt, 1); //  probe_counter + 1);
	if (retval) {
		printk ("my_axi_dma_probe: cdev_add() failed\n");
		rc = retval;
		goto error4;
	}
	
	lp->driver_class = class_create(THIS_MODULE, lp->driver_name );
	if (IS_ERR(lp->driver_class)) {
		rc = PTR_ERR(lp->driver_class);
		printk ("my_axi_dma_probe: class_create() failed\n");
		goto error5;
	}

	if (IS_ERR(device_create(lp->driver_class, dev, devt, NULL, "%s%d", lp->driver_name, 0))) {
		rc = -ENODEV;
		printk ("my_axi_dma_probe: device_create() failed\n");
		goto error6;
	}
	printk ("my_axi_dma_probe: probe no %d , done creating character device: major : %d...\n", probe_counter, MAJOR(lp->devt) );

	// inside the main structure of the device, i want to keep the device number and use it for print messages for better debugging. 
	lp->dma_device_number = probe_counter;
	
	probe_counter++;
	
	/* setup pointers and init the dma */
	lp->dev = dev; 
	lp->s2mm_pointer = 0; 
	lp->mm2s_pointer = 0; 
	lp->s2mm_busy = 0;
	lp->mm2s_busy = 0;
	lp->driver_dma_size_of_s2mm_one_buffer = DRIVER_DMA_SIZE_OF_ONE_BUFFER; 
	lp->driver_dma_size_of_mm2s_one_buffer = DRIVER_DMA_SIZE_OF_ONE_BUFFER; 
	lp->number_of_buffers_mm2s = 1;
	lp->number_of_buffers_s2mm = 1; 
	lp->total_blocks_to_mm2s = 1; 
	lp->total_blocks_to_s2mm = 1; 
	lp->set_s2mm_mmap = 1; 
	lp->set_mm2s_mmap = 0; 
	lp->set_buffer_no_mmap = 0;
	lp->print_isr_messages = 0; 
			
	return 0;
error6:
	class_destroy(lp->driver_class);
error5:
	cdev_del(&lp->cdev);
error4:
	unregister_chrdev_region(lp->devt, 1);
error3:
	if (lp->irq_mm2s)
		free_irq(lp->irq_mm2s, lp);
	if (lp->irq_s2mm)
		free_irq(lp->irq_s2mm, lp);
error2:
	release_mem_region(lp->mem_start, lp->mem_end - lp->mem_start + 1);
error1:
	kfree(lp);
	dev_set_drvdata(dev, NULL);
	return rc;
}

/************************************************************************************
 * 
 * my_axi_dma_remove
 * 
 * ***********************************************************************************/

static int my_axi_dma_remove(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct my_axi_dma_local *lp = dev_get_drvdata(dev);

	if (!lp)
		return 0;

	device_destroy(lp->driver_class, lp->devt);
	class_destroy(lp->driver_class);

	cdev_del(&lp->cdev);
	unregister_chrdev_region(lp->devt, 1);

	if (lp->irq_mm2s)
		free_irq(lp->irq_mm2s, lp);
	if (lp->irq_s2mm)
		free_irq(lp->irq_s2mm, lp);
	iounmap(lp->base_addr);
	release_mem_region(lp->mem_start, lp->mem_end - lp->mem_start + 1);
	kfree(lp);
	dev_set_drvdata(dev, NULL);
	return 0;
}

/************************************************************************************
 * 
 * match structure
 * 
 * ***********************************************************************************/

static struct of_device_id my_axi_dma_of_match[] = {
	{ .compatible = "xlnx,my-axi-dma-wrapper-1.0", },
	{ .compatible = "xlnx,my-axi-dma-wrapper-zynquplus-1.0", },
	{ /* end of list */ },
};
MODULE_DEVICE_TABLE(of, my_axi_dma_of_match);

/************************************************************************************
 * 
 * platform driver 
 * 
 * ***********************************************************************************/

static struct platform_driver my_axi_dma_driver = {
	.driver = {
		.name = DRIVER_NAME,
		.owner = THIS_MODULE,
		.of_match_table	= my_axi_dma_of_match,
	},
	.probe		= my_axi_dma_probe,
	.remove		= my_axi_dma_remove,
};

/************************************************************************************
 * 
 * axi dma init 
 * 
 * ***********************************************************************************/

static int __init my_axi_dma_init(void)
{
	printk("my-axi-dma-driver: init.\n");

	return platform_driver_register(&my_axi_dma_driver);
}


static void __exit my_axi_dma_exit(void)
{
	platform_driver_unregister(&my_axi_dma_driver);
	printk(KERN_ALERT "my-axi-dma-driver: exit.\n");
}

module_init(my_axi_dma_init);
module_exit(my_axi_dma_exit);
