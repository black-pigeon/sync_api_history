#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "axi_sdr_ctrl.h"

int main(void)
{
    axi_sdr_ctrl sdr_ctrl;
    uint64_t dna;

    if (axi_sdr_ctrl_init(&sdr_ctrl, AXI_SDR_CTRL_BASE_ADDR, AXI_SDR_CTRL_RANGE) < 0)
    {
        fprintf(stderr, "axi_sdr_ctrl_init failed\n");
        return 1;
    }

    dna = axi_sdr_ctrl_get_dna(&sdr_ctrl);
    printf("device dna: 0x%016" PRIx64 "\n", dna);

    axi_sdr_ctrl_exit(&sdr_ctrl);
    return dna == 0u ? 1 : 0;
}
