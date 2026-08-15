# E200 IQTAXI strict-timestamp release candidate

Release date: 2026-08-15

This release candidate is the first E200 IQTAXI stack validated with an
unmodified srsRAN_4G LTE eNB and UE on two E200 boards.  TX timestamps are not
ignored, both boards use an external 10 MHz reference, and the tested RX gain
is 40 dB.

## Source commits

- `ae400ca` - FPGA timestamped TX burst protocol, SOB/EOB/sequence handling,
  async TX events, artifact export metadata, and Icarus regressions.
- `05c021a` - E200 AD9361 low-rate RX/TX FIR and safe sample-rate switching.
- `fcac40c` - IQTAXI/UHD native tick timestamps, strict timed TX, async
  metadata, stream epoch cleanup, external clock status, TX gain semantics,
  and rate/time rebasing.
- `28cf89d` - SD updater reboot handling.

The SD package manifest uses source version `28cf89d7`.

## Reproducible artifacts

| Artifact | SHA-256 |
| --- | --- |
| FPGA `e200_iqtaxi.bit` | `c8d44d13bbbe28f262c0394295ac4418fe0a223ea755196d1adaa2794dd83744` |
| FPGA `e200_iqtaxi.xsa` | `069d0fd9c15f45e278f0ebc81bab89bc8fd22ca800a3ab5228c5a93afc76692e` |
| Standalone `e200_v25_server` build | `7d456f03b044f7a450a40dffbb6b9ff1dd7dd4294f065abfeb513a0a3226657c` |
| Rootfs `e200_v25_server` | `b5e9d285ded8dd65a72bb6107b6faac11d8848bfd3b320c167fe8deba4204cb7` |
| Host `libIQTaxiUHD.so` | `bfceb49dd1d32b6b6f25d7d5baeff7242241a27e741793ae2106e638b23160fc` |
| `rootfs.cpio.gz` | `5642ea38ef1a0ca1aba58c10c8f6dbc98f2a5a73488193d6491c23ad8a4495c2` |
| `e200-sd.frm` | `3ae221dada78bf9862cc8286ee21ea87e4f0323279777240af99f8e8919fbc2a` |

The rootfs binary is stripped by Buildroot, so its hash intentionally differs
from the standalone CMake build.

## Verification

FPGA regression:

```sh
hdl/antsdr_e200/lib/iq_framework/tb/run_iverilog.sh
```

The three regressions pass:

- timed burst scheduling, SOB/EOB, sequence recovery, late and underrun paths;
- eight continuous samples through the real ADI unpack path;
- serialization of burst ACK, underflow, sequence and time async events.

LTE results with `ignore_tx_timestamps=false`:

| PRB | Sample rate | Result |
| ---: | ---: | --- |
| 6 | 1.92 MSps | attached |
| 25 | 5.76 MSps | attached |
| 50 | 11.52 MSps | attached |
| 75 | 15.36 MSps | attached |
| 100 | 23.04 MSps | cell and PRACH detected; RX UDP overflow prevents attach |

For this candidate, srsRAN uses `time_adv_nsamples=215`.  The same value is
valid at 25, 50, 75, and 100 PRB and represents a fixed E200 pipeline delay,
not a bandwidth-dependent setting.  Automatic compensation belongs in the
IQTAXI/UHD antenna timestamp semantics and is not enabled in this already
validated candidate.

The 100 PRB limitation is host-network receive capacity at roughly 64 kpps,
observed as NIC FIFO/missed errors and 360/720-sample timestamp jumps.  It is
not a TX timestamp or PRACH timing failure.
