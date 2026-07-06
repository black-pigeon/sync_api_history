#!/usr/bin/env python3
import argparse
import os
import socket
import sys
from pathlib import Path


DEFAULT_PORT = 49312
MAX_RESPONSE_BYTES = 128 * 1024


def recv_exact(sock, size):
    data = bytearray()
    while len(data) < size:
        chunk = sock.recv(size - len(data))
        if not chunk:
            raise RuntimeError("connection closed while receiving data")
        data.extend(chunk)
    return bytes(data)


def recv_line(sock, max_len=1024):
    data = bytearray()
    while len(data) < max_len:
        ch = sock.recv(1)
        if not ch:
            raise RuntimeError("connection closed while receiving line")
        if ch == b"\n":
            return data.decode("utf-8", errors="replace").rstrip("\r")
        if ch != b"\r":
            data.extend(ch)
    raise RuntimeError("response line is too long")


def send_file(sock, path, progress):
    size = path.stat().st_size
    sent = 0
    with path.open("rb") as src:
        while True:
            chunk = src.read(64 * 1024)
            if not chunk:
                break
            sock.sendall(chunk)
            sent += len(chunk)
            if progress:
                pct = int((sent / size) * 50) if size else 50
                print(f"{pct}% Uploading firmware package {sent}/{size} bytes")
    return size


def read_sized_payload(sock, header, context):
    parts = header.split(" ", 1)
    if len(parts) != 2:
        raise RuntimeError(f"invalid {context} header: {header}")
    try:
        size = int(parts[1])
    except ValueError as exc:
        raise RuntimeError(f"invalid {context} size: {header}") from exc
    if size < 0 or size > MAX_RESPONSE_BYTES:
        raise RuntimeError(f"{context} payload too large: {size}")
    return recv_exact(sock, size).decode("utf-8", errors="replace")


def parse_key_value_payload(payload):
    values = {}
    for line in payload.splitlines():
        key, sep, value = line.partition("=")
        if sep:
            values[key.strip()] = value.strip()
    return values


def read_status_payload(host, port, timeout):
    with socket.create_connection((host, port), timeout=timeout) as sock:
        sock.settimeout(timeout)
        sock.sendall(b"STATUS\n")
        header = recv_line(sock)
        if header.startswith("ERR "):
            raise RuntimeError(header[4:])
        if not header.startswith("OK "):
            raise RuntimeError(f"unexpected status response: {header}")
        return read_sized_payload(sock, header, "status")


def send_simple_payload_command(host, port, timeout, command, context):
    with socket.create_connection((host, port), timeout=timeout) as sock:
        sock.settimeout(timeout)
        sock.sendall(command.encode("ascii") + b"\n")
        header = recv_line(sock)
        if header.startswith("ERR "):
            raise RuntimeError(header[4:])
        if not header.startswith("OK "):
            raise RuntimeError(f"unexpected {context} response: {header}")
        return read_sized_payload(sock, header, context)


def preflight_update(args):
    if args.mode != "qspi":
        return

    payload = read_status_payload(args.host, args.port, args.timeout)
    status = parse_key_value_payload(payload)
    if status.get("qspi_supported") == "no" or status.get("format") == "e200-firmware-update-status-v1":
        message = status.get(
            "qspi_message",
            "E200 does not support QSPI firmware updates; use SD update.",
        )
        raise RuntimeError(message)


def status(args):
    print(read_status_payload(args.host, args.port, args.timeout), end="")


def uoe_netcfg(args):
    print(
        send_simple_payload_command(
            args.host, args.port, args.timeout, "GET_UOE_NETCFG", "UOE netcfg"
        ),
        end="",
    )


def set_ip_addr(args):
    print(
        send_simple_payload_command(
            args.host,
            args.port,
            args.timeout,
            f"SET_IP_ADDR {args.ip}",
            "set IP address",
        ),
        end="",
    )


def set_mac_addr(args):
    print(
        send_simple_payload_command(
            args.host,
            args.port,
            args.timeout,
            f"SET_MAC_ADDR {args.mac}",
            "set MAC address",
        ),
        end="",
    )


def update(args):
    package = Path(args.package)
    if args.mode not in ("qspi", "sd"):
        raise RuntimeError(f"unsupported update mode: {args.mode}")
    if not package.is_file():
        raise RuntimeError(f"firmware package not found: {package}")
    if package.stat().st_size == 0:
        raise RuntimeError(f"firmware package is empty: {package}")

    preflight_update(args)

    size = package.stat().st_size
    reboot_flag = 0
    final_output = ""

    with socket.create_connection((args.host, args.port), timeout=args.timeout) as sock:
        sock.settimeout(args.timeout)
        header = f"UPDATE {args.mode} {reboot_flag} {size}\n".encode("ascii")
        sock.sendall(header)
        send_file(sock, package, args.progress)

        while True:
            line = recv_line(sock)
            if line.startswith("ERR "):
                raise RuntimeError(line[4:])
            if line.startswith("PROGRESS "):
                if args.progress:
                    _, pct, *message = line.split(" ")
                    print(f"{pct}% {' '.join(message)}".rstrip())
                continue
            if line.startswith("LOG "):
                text = read_sized_payload(sock, line, "log")
                if args.log:
                    print(text, end="")
                continue
            if line.startswith("FAIL "):
                text = read_sized_payload(sock, line, "failure")
                raise RuntimeError(text.rstrip())
            if line.startswith("DONE "):
                final_output = read_sized_payload(sock, line, "done")
                break
            raise RuntimeError(f"unexpected update response: {line}")

    if final_output and not args.log:
        if not final_output.endswith("\n"):
            final_output += "\n"
        print(final_output, end="")
    print("TCP firmware update complete.")


def main():
    parser = argparse.ArgumentParser(
        description="E200/E206 host-side TCP firmware update client"
    )
    parser.add_argument("--host", default=os.environ.get("E206_HOST", "192.168.1.10"))
    parser.add_argument(
        "--port",
        type=int,
        default=int(os.environ.get("E206_FW_PORT", str(DEFAULT_PORT))),
    )
    parser.add_argument("--timeout", type=float, default=30.0)

    sub = parser.add_subparsers(dest="command")

    status_parser = sub.add_parser("status", help="read board firmware service status")
    status_parser.set_defaults(func=status)

    uoe_parser = sub.add_parser(
        "uoe-netcfg", help="read persistent UOE IP/MAC from QSPI"
    )
    uoe_parser.set_defaults(func=uoe_netcfg)

    set_ip_parser = sub.add_parser(
        "set-ip-addr", help="write persistent UOE IP address to QSPI"
    )
    set_ip_parser.add_argument("ip", help="IPv4 address, for example 192.168.1.20")
    set_ip_parser.set_defaults(func=set_ip_addr)

    set_mac_parser = sub.add_parser(
        "set-mac-addr", help="write persistent UOE MAC address to QSPI"
    )
    set_mac_parser.add_argument(
        "mac", help="MAC address, for example E0:78:A3:00:00:22"
    )
    set_mac_parser.set_defaults(func=set_mac_addr)

    update_parser = sub.add_parser("update", help="upload and install firmware package")
    update_parser.add_argument("package", help="path to a board firmware .frm package")
    update_parser.add_argument("--mode", choices=("qspi", "sd"), default="qspi")
    update_parser.add_argument(
        "--reboot",
        action="store_true",
        help="deprecated compatibility option; E206 updates now require manual reboot",
    )
    update_parser.add_argument("--no-progress", dest="progress", action="store_false")
    update_parser.add_argument("--quiet-log", dest="log", action="store_false")
    update_parser.set_defaults(func=update, progress=True, log=True)

    args = parser.parse_args()
    if not hasattr(args, "func"):
        parser.print_help()
        return 2

    try:
        args.func(args)
        return 0
    except (OSError, RuntimeError) as exc:
        print(f"e206_fw_tcp_update.py: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
