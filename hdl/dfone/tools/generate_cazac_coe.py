#!/usr/bin/env python3
"""Generate CAZAC/Zadoff-Chu calibration sequences as Vivado COE files."""

from __future__ import annotations

import argparse
import math
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Generate a constant-amplitude Zadoff-Chu CAZAC sequence."
    )
    parser.add_argument("--length", type=int, default=1024, help="sequence length")
    parser.add_argument(
        "--root",
        type=int,
        default=127,
        help="ZC root index; must be coprime with length",
    )
    parser.add_argument(
        "--amplitude",
        type=int,
        default=2047,
        help="integer full-scale amplitude used for I/Q COE values",
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=Path("hdl/dfone/lib/coes/generated"),
        help="directory for generated COE and plot files",
    )
    parser.add_argument(
        "--prefix",
        default="src_block_zc1024",
        help="output filename prefix",
    )
    parser.add_argument(
        "--positive-phase",
        action="store_true",
        help="use exp(+j*phase) instead of the default exp(-j*phase)",
    )
    return parser.parse_args()


def zadoff_chu(length: int, root: int, positive_phase: bool) -> np.ndarray:
    if length < 2:
        raise ValueError("length must be at least 2")
    if root <= 0 or root >= length:
        raise ValueError("root must satisfy 0 < root < length")
    if math.gcd(root, length) != 1:
        raise ValueError("root must be coprime with length")

    n = np.arange(length, dtype=np.float64)
    if length % 2:
        phase = math.pi * root * n * (n + 1.0) / length
    else:
        phase = math.pi * root * n * n / length
    if positive_phase:
        return np.exp(1j * phase)
    return np.exp(-1j * phase)


def quantize(values: np.ndarray, amplitude: int) -> np.ndarray:
    if amplitude < 1:
        raise ValueError("amplitude must be positive")
    return np.clip(np.rint(values * amplitude), -amplitude, amplitude).astype(np.int16)


def write_coe(path: Path, values: np.ndarray) -> None:
    with path.open("w", encoding="ascii") as f:
        f.write("memory_initialization_radix=10;\n")
        f.write("memory_initialization_vector=\n")
        for idx, value in enumerate(values):
            end = ";\n" if idx == len(values) - 1 else ",\n"
            f.write(f"{int(value)}{end}")


def plot_sequence(path: Path, seq: np.ndarray, i_data: np.ndarray, q_data: np.ndarray) -> None:
    n = np.arange(len(seq))
    spectrum = np.fft.fftshift(np.fft.fft(seq))
    spectrum_db = 20.0 * np.log10(np.maximum(np.abs(spectrum), 1e-12))
    autocorr = np.fft.ifft(np.fft.fft(seq) * np.conj(np.fft.fft(seq)))
    autocorr_db = 20.0 * np.log10(np.maximum(np.abs(autocorr) / len(seq), 1e-12))

    fig, axes = plt.subplots(2, 2, figsize=(12, 8), constrained_layout=True)
    axes[0, 0].plot(n, i_data, label="I")
    axes[0, 0].plot(n, q_data, label="Q", alpha=0.8)
    axes[0, 0].set_title("Quantized I/Q")
    axes[0, 0].set_xlabel("sample")
    axes[0, 0].grid(True)
    axes[0, 0].legend()

    axes[0, 1].plot(n, np.abs(seq))
    axes[0, 1].set_title("Magnitude")
    axes[0, 1].set_xlabel("sample")
    axes[0, 1].set_ylim(0.95, 1.05)
    axes[0, 1].grid(True)

    axes[1, 0].plot(spectrum_db)
    axes[1, 0].set_title("FFT Magnitude")
    axes[1, 0].set_xlabel("bin")
    axes[1, 0].set_ylabel("dB")
    axes[1, 0].grid(True)

    axes[1, 1].plot(autocorr_db)
    axes[1, 1].set_title("Cyclic Autocorrelation")
    axes[1, 1].set_xlabel("lag")
    axes[1, 1].set_ylabel("dB, normalized")
    axes[1, 1].grid(True)

    fig.savefig(path, dpi=150)
    plt.close(fig)


def main() -> None:
    args = parse_args()
    seq = zadoff_chu(args.length, args.root, args.positive_phase)
    i_data = quantize(seq.real, args.amplitude)
    q_data = quantize(seq.imag, args.amplitude)

    args.output_dir.mkdir(parents=True, exist_ok=True)
    i_path = args.output_dir / f"{args.prefix}_i.coe"
    q_path = args.output_dir / f"{args.prefix}_q.coe"
    plot_path = args.output_dir / f"{args.prefix}.png"

    write_coe(i_path, i_data)
    write_coe(q_path, q_data)
    plot_sequence(plot_path, seq, i_data, q_data)

    print(f"length={args.length} root={args.root} amplitude={args.amplitude}")
    print(f"I COE: {i_path}")
    print(f"Q COE: {q_path}")
    print(f"Plot : {plot_path}")


if __name__ == "__main__":
    main()
