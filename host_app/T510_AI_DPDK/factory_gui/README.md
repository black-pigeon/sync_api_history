# T510-AI Factory Authorization GUI

This is an internal factory tool for programming and verifying T510-AI EEPROM
authorization records. It is intentionally separate from the customer GUI.

## Transport

The GUI talks to the board-side factory TCP service, not SSH.
The GUI implements the TCP protocol and RSA-SHA256 signing directly in C++ with
OpenSSL. The Python helper under `tools/` is kept only as an optional command-line
debug/batch utility.

Board service:

```text
/usr/sbin/t510-ai-factoryd
```

Default TCP port:

```text
49312
```

The TCP protocol follows the DFONE maintenance style:

```text
GET_KEY_MATERIAL
CHECK_AUTH [eeprom_path]
WRITE_AUTH <size> [eeprom_path]
```

Responses are:

```text
OK <size>
<payload>
```

or:

```text
FAIL <size>
<payload>
```

## What It Does

1. Reads board-unique material from the target factory TCP service:
   - QSPI unique ID
   - ZynqMP DNA
2. Signs that material with the factory private key on the factory PC.
3. Sends the signed authorization record to the board over TCP.
4. The board writes the record to EEPROM and verifies it locally.
5. The factory PC saves the board key and signed authorization text under the
   artifacts directory for traceability.

The private key must stay on the factory PC. Only the public key belongs in the
T510-AI image at:

```text
board/t510-ai/buildroot/rootfs-overlay/etc/t510-ai/auth-public.pem
```

The GUI uses repository-root paths for factory keys by default, even when the
binary is launched from a build directory:

```text
factory-auth/t510-ai/microphase-factory-private.pem
factory-auth/t510-ai/microphase-factory-public.pem
factory-auth/t510-ai/artifacts/
```

## Build

From the repository root:

```bash
cmake -S host_app/T510_AI_DPDK -B build/t510-ai-factory-gui -DCMAKE_BUILD_TYPE=Release
cmake --build build/t510-ai-factory-gui --target t510_ai_factory_gui -j
```

Run:

```bash
./build/t510-ai-factory-gui/t510_ai_factory_gui
```

## Board Image Requirements

Build and boot a T510-AI image that contains:

- `/usr/bin/t510-ai-auth`
- `/usr/sbin/t510-ai-factoryd`
- `/etc/init.d/S92t510-ai-factoryd`
- `/etc/t510-ai/auth-public.pem`
- the enabled EEPROM device tree nodes
- a BOOT.BIN whose PMUFW was built with `PMUFW_ENABLE_EFUSE_ACCESS := 1`

The init script starts the service automatically. To start it manually:

```bash
/etc/init.d/S92t510-ai-factoryd start
```

Or run the daemon directly:

```bash
/usr/sbin/t510-ai-factoryd -p 49312
```

## Factory PC Requirements

- `python3`
- `openssl`
- GUI dependencies already used by the T510-AI host GUI: GLFW, GLEW, OpenGL

SSH is not required for normal authorization.

## First-Time Key Setup

Click `Generate Key Pair`, or generate the pair manually:

```bash
mkdir -p factory-auth/t510-ai
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:3072 \
  -out factory-auth/t510-ai/microphase-factory-private.pem
chmod 0400 factory-auth/t510-ai/microphase-factory-private.pem
openssl pkey -in factory-auth/t510-ai/microphase-factory-private.pem \
  -pubout -out factory-auth/t510-ai/microphase-factory-public.pem
```

Copy the generated public key into the board image overlay before creating the
production image:

```bash
cp factory-auth/t510-ai/microphase-factory-public.pem \
  board/t510-ai/buildroot/rootfs-overlay/etc/t510-ai/auth-public.pem
```

After changing the factory key pair, rebuild and boot a new image so the board
uses the matching public key.

Do not copy the private key into the board image.

## Programming One Board

1. Boot the board.
2. Make sure the factory PC can reach the board factory TCP service:

   ```bash
   python3 host_app/T510_AI_DPDK/tools/t510_ai_eeprom_auth.py \
     --device-ip 192.168.10.3 \
     --read-board-key
   ```

3. Start `t510_ai_factory_gui`.
4. Set `Device IP`, for example `192.168.10.3`.
5. Keep `Factory Port` as `49312` unless the board was started with another port.
6. Leave `Remote EEPROM` empty unless the board-side auto-detection cannot find
   the correct EEPROM.
7. Click `Read Board Key`.
8. Click `Program EEPROM And Verify`.

On success, the output log ends with:

```text
T510-AI factory authorization complete: board_id=<hex>
```

The GUI saves per-board artifacts under:

```text
factory-auth/t510-ai/artifacts/
```

## Optional Command-Line Equivalent

The standalone Python helper can run the same flow for debugging or batch
factory scripts:

```bash
python3 host_app/T510_AI_DPDK/tools/t510_ai_eeprom_auth.py \
  --factory-program \
  --device-ip 192.168.10.3 \
  --port 49312 \
  --private-key factory-auth/t510-ai/microphase-factory-private.pem \
  --artifacts-dir factory-auth/t510-ai/artifacts
```

Verify only:

```bash
python3 host_app/T510_AI_DPDK/tools/t510_ai_eeprom_auth.py \
  --device-ip 192.168.10.3 \
  --verify-device
```
