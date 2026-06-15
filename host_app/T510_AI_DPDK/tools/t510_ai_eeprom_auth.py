#!/usr/bin/env python3
"""Generate and program T510-AI EEPROM authorization records."""

from __future__ import annotations

import argparse
import base64
import datetime as _datetime
import pathlib
import re
import socket
import subprocess
import sys
import tempfile


AUTH_FORMAT = "t510-ai-hardware-auth-v1"
AUTH_VENDOR = "microphase"
AUTH_PRODUCT = "t510-ai"
DEFAULT_FACTORY_PORT = 49312
MAX_FACTORY_RESPONSE = 64 * 1024


def manifest_get(path: pathlib.Path, key: str) -> str:
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.startswith(f"{key}="):
            return line[len(key) + 1 :].strip()
    raise SystemExit(f"missing {key} in {path}")


def normalize_hex(value: str, expected_len: int | None = None) -> str:
    value = "".join(re.findall(r"[0-9a-fA-F]", value)).lower()
    if not value or len(value) % 2 != 0:
        raise SystemExit(f"invalid hex value: {value!r}")
    if expected_len is not None and len(value) != expected_len:
        raise SystemExit(f"invalid hex length: got {len(value)}, expected {expected_len}")
    if set(value) in ({"0"}, {"f"}):
        raise SystemExit(f"constant hex value is not usable: {value}")
    return value


def signed_text(qspi_uid: str, zynqmp_dna: str) -> str:
    return (
        f"format={AUTH_FORMAT}\n"
        f"vendor={AUTH_VENDOR}\n"
        f"product={AUTH_PRODUCT}\n"
        f"qspi_unique_id={qspi_uid}\n"
        f"zynqmp_dna={zynqmp_dna}\n"
    )


def openssl_sign(private_key: pathlib.Path, data: bytes) -> str:
    with tempfile.TemporaryDirectory() as tmp:
        tmpdir = pathlib.Path(tmp)
        signed_path = tmpdir / "signed.txt"
        sig_path = tmpdir / "signature.bin"
        signed_path.write_bytes(data)
        subprocess.run(
            ["openssl", "dgst", "-sha256", "-sign", str(private_key), "-out", str(sig_path), str(signed_path)],
            check=True,
        )
        return base64.b64encode(sig_path.read_bytes()).decode("ascii")


def build_auth(board_key: pathlib.Path, private_key: pathlib.Path) -> str:
    qspi_uid = normalize_hex(manifest_get(board_key, "qspi_unique_id"))
    zynqmp_dna = normalize_hex(manifest_get(board_key, "zynqmp_dna"), expected_len=24)
    text = signed_text(qspi_uid, zynqmp_dna)
    signature = openssl_sign(private_key, text.encode("ascii"))
    return f"{text}signature={signature}\n"


def write_local_eeprom(eeprom: pathlib.Path, auth_text: str) -> None:
    payload = auth_text.encode("ascii") + b"\0"
    with eeprom.open("r+b", buffering=0) as f:
        f.write(payload)
    readback = eeprom.read_bytes()[: len(payload)]
    if readback != payload:
        raise SystemExit(f"EEPROM readback mismatch: {eeprom}")


def recv_line(sock: socket.socket, max_len: int = 1024) -> str:
    data = bytearray()
    while len(data) < max_len:
        chunk = sock.recv(1)
        if not chunk:
            raise RuntimeError("connection closed while reading response line")
        if chunk == b"\n":
            return data.decode("ascii", errors="replace").rstrip("\r")
        if chunk != b"\r":
            data.extend(chunk)
    raise RuntimeError("response line is too long")


def recv_exact(sock: socket.socket, size: int) -> bytes:
    chunks: list[bytes] = []
    remaining = size
    while remaining > 0:
        chunk = sock.recv(remaining)
        if not chunk:
            raise RuntimeError("connection closed while reading response payload")
        chunks.append(chunk)
        remaining -= len(chunk)
    return b"".join(chunks)


def factory_request(host: str, port: int, command: str, payload: bytes | None = None) -> str:
    with socket.create_connection((host, port), timeout=30.0) as sock:
        sock.sendall(command.encode("ascii") + b"\n")
        if payload:
            sock.sendall(payload)

        line = recv_line(sock)
        if line.startswith("ERR "):
            raise RuntimeError(line[4:])
        try:
            tag, size_text = line.split(" ", 1)
            size = int(size_text)
        except ValueError as exc:
            raise RuntimeError(f"invalid factory service response: {line!r}") from exc
        if size < 0 or size > MAX_FACTORY_RESPONSE:
            raise RuntimeError(f"invalid factory service payload size: {size}")

        text = recv_exact(sock, size).decode("utf-8", errors="replace")
        if tag == "OK":
            return text
        if tag == "FAIL":
            raise RuntimeError(text.strip() or "factory service command failed")
        raise RuntimeError(f"invalid factory service response tag: {tag}")


def read_device_board_key(host: str, port: int) -> str:
    return factory_request(host, port, "GET_KEY_MATERIAL")


def program_device(host: str, port: int, auth_text: str, eeprom: str | None) -> str:
    payload = auth_text.encode("ascii")
    command = f"WRITE_AUTH {len(payload)}"
    if eeprom:
        command += f" {eeprom}"
    return factory_request(host, port, command, payload)


def verify_device(host: str, port: int, eeprom: str | None) -> str:
    command = "CHECK_AUTH"
    if eeprom:
        command += f" {eeprom}"
    return factory_request(host, port, command)


def build_auth_from_text(board_key_text: str, private_key: pathlib.Path) -> tuple[str, str]:
    with tempfile.TemporaryDirectory() as tmp:
        board_key = pathlib.Path(tmp) / "board-key.txt"
        board_key.write_text(board_key_text, encoding="utf-8")
        auth_text = build_auth(board_key, private_key)
        board_id = normalize_hex(manifest_get(board_key, "board_id"), expected_len=32)
        return auth_text, board_id


def factory_program_device(
    host: str,
    port: int,
    private_key: pathlib.Path,
    artifacts_dir: pathlib.Path | None,
    eeprom: str | None,
) -> None:
    print(f"reading board key from {host}:{port}...")
    board_key_text = read_device_board_key(host, port)
    auth_text, board_id = build_auth_from_text(board_key_text, private_key)

    if artifacts_dir:
        stamp = _datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
        out_dir = artifacts_dir / f"{board_id}-{stamp}"
        out_dir.mkdir(parents=True, exist_ok=True)
        (out_dir / "t510-ai-board-key.txt").write_text(board_key_text, encoding="utf-8")
        (out_dir / "t510-ai-auth.txt").write_text(auth_text, encoding="ascii")
        print(f"saved artifacts: {out_dir}")

    print(f"programming EEPROM on {host}:{port}...")
    program_output = program_device(host, port, auth_text, eeprom)
    print(program_output, end="" if program_output.endswith("\n") else "\n")

    print(f"verifying EEPROM authorization on {host}:{port}...")
    verify_output = verify_device(host, port, eeprom)
    print(verify_output, end="" if verify_output.endswith("\n") else "\n")
    print(f"T510-AI factory authorization complete: board_id={board_id}")


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--board-key", type=pathlib.Path, help="board key text from t510-ai-auth --key-material")
    parser.add_argument("--private-key", type=pathlib.Path, help="factory private key PEM")
    parser.add_argument("--out", type=pathlib.Path, help="write authorization text to this file")
    parser.add_argument("--write-eeprom", type=pathlib.Path, help="write local sysfs EEPROM node directly")
    parser.add_argument("--device-ip", default="192.168.10.3", help="target board factory TCP service IP")
    parser.add_argument("--port", type=int, default=DEFAULT_FACTORY_PORT, help="target board factory TCP service port")
    parser.add_argument("--read-board-key", action="store_true", help="read board key from target board over TCP")
    parser.add_argument("--verify-device", action="store_true", help="verify target board EEPROM authorization over TCP")
    parser.add_argument("--factory-program", action="store_true", help="read key, sign, program, and verify target board over TCP")
    parser.add_argument("--artifacts-dir", type=pathlib.Path, help="save board key and authorization text under this directory")
    parser.add_argument("--remote-eeprom", help="EEPROM sysfs path to pass to the target board")
    args = parser.parse_args(argv)

    if args.read_board_key:
        print(read_device_board_key(args.device_ip, args.port), end="")
        return 0

    if args.verify_device:
        print(verify_device(args.device_ip, args.port, args.remote_eeprom), end="")
        return 0

    if not args.private_key or not args.private_key.is_file():
        raise SystemExit(f"missing private key: {args.private_key}")

    if args.factory_program:
        factory_program_device(
            args.device_ip,
            args.port,
            args.private_key,
            args.artifacts_dir,
            args.remote_eeprom,
        )
        return 0

    if not args.board_key or not args.board_key.is_file():
        raise SystemExit("missing --board-key file")

    auth_text = build_auth(args.board_key, args.private_key)

    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(auth_text, encoding="ascii")
        print(f"wrote {args.out}")
    else:
        print(auth_text, end="")

    if args.write_eeprom:
        write_local_eeprom(args.write_eeprom, auth_text)
        print(f"programmed {args.write_eeprom}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
