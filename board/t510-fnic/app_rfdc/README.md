# t510-fnic-rfdc

T510_FNIC PS-side RFDC/LMK userspace control program.

This is based on the T510_AI `app_rfdc` program, with the 100G datapath
assumptions removed for the current T510_FNIC bring-up stage.

## Current Scope

- Initialize LMK04828 through `/dev/spidev1.0`.
- Bring up the RFDC using the Linux device-tree RFDC node generated from XSA.
- Dump ADC/DAC tile and block state.
- Set ADC/DAC IF/NCO frequency from the command line.

The old T510_AI remote server path is still present for compatibility, but it
requires the T510_AI-style SDR control register block. The current T510_FNIC PL
does not yet instantiate that block, so normal boot uses one-shot RFDC bring-up
instead of `--server`.

## Build

Inside the repository:

```bash
make -C board/t510-fnic/app_rfdc
```

Buildroot builds and installs this program automatically when
`BR2_PACKAGE_T510_FNIC_RFDC=y`.

## Run

Show RFDC state:

```bash
t510-fnic-rfdc
```

Skip LMK initialization:

```bash
t510-fnic-rfdc --skip-lmk-init
```

Set ADC/DAC IF/NCO frequency:

```bash
t510-fnic-rfdc --type adc --tile 0 --block 0 --freq 1850
t510-fnic-rfdc --type dac --tile 0 --block 0 --freq 1850
```
