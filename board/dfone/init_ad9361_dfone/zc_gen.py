
import tkinter as tk
from tkinter import ttk, messagebox
import adi
import numpy as np

NCARRIERS = 601


class OFDM:
    def __init__(self, K, Kon, CP):
        self.k = K
        self.kon = Kon
        self.cp = CP


def get_fft_size(sample_rate):
    return int(sample_rate / 15e3)


def get_cp_lengths(sample_rate):
    long_cp_len = int(np.round(1 / 192000 * sample_rate))
    short_cp_len = int(np.round(0.0000046875 * sample_rate))
    return long_cp_len, short_cp_len


def zcsequence_t(u: int, seq_length: int, q: int = 0) -> np.array:
    zcseq = np.exp(-1j * np.pi * u * np.arange(seq_length) * (np.arange(seq_length) + 1) / seq_length)
    return zcseq


def ofdm_modulation(ofdm, data):
    xk = np.zeros(ofdm.k, dtype=complex)
    off = int(np.ceil((ofdm.k - ofdm.kon) / 2))
    xk[off:off + ofdm.kon] = data
    xk = np.fft.fftshift(xk)
    xn = np.fft.ifft(xk)
    xn_symbol = np.hstack([xn[-ofdm.cp:], xn])
    return xn_symbol, xn


def create_correlat_taps(root, ofdm):
    zcseq = zcsequence_t(root, NCARRIERS)
    zcseq[NCARRIERS // 2] = 0
    zc_seqs, zc_taps = ofdm_modulation(ofdm, zcseq)
    return zc_seqs, zc_taps


def gen_payload(ofdm, data):
    src_data = np.hstack([data[:(NCARRIERS - 1) // 2], 0, data[(NCARRIERS - 1) // 2:]])
    xk = np.zeros(ofdm.k, dtype=complex)
    off = int(np.ceil((ofdm.k - ofdm.kon) / 2))
    xk[off:off + ofdm.kon] = src_data
    xk = np.fft.fftshift(xk)
    xn = np.fft.ifft(xk)
    payload = np.hstack([xn[-ofdm.cp:], xn])
    return payload


def random_qam():
    qam = np.array([1 + 1j, 1 - 1j, -1 + 1j, -1 - 1j]) / np.sqrt(2)
    return np.random.choice(qam, size=NCARRIERS - 1, replace=True)


def create_dummy(signal_len, sigma2):
    noise = np.sqrt(sigma2 / 2) * (np.random.randn(signal_len) + 1j * np.random.randn(signal_len))
    return noise


def add_cfo(signal, cfo, ts):
    return signal * np.exp(2j * np.pi * cfo * np.arange(len(signal)) * ts)


def generate_ofdm_frames(sample_rate):
    fft_bins = get_fft_size(sample_rate)
    long_cp_len, short_cp_len = get_cp_lengths(sample_rate)
    ofdm_zc_short_cp = OFDM(fft_bins, NCARRIERS, short_cp_len)
    ofdm_zc_long_cp = OFDM(fft_bins, NCARRIERS, long_cp_len)

    payloads = [random_qam() for _ in range(7)]
    symbol_0 = gen_payload(ofdm_zc_long_cp, payloads[0])
    symbol_1 = gen_payload(ofdm_zc_short_cp, payloads[1])
    symbol_2 = gen_payload(ofdm_zc_short_cp, payloads[2])
    zc_seqs_600, _ = create_correlat_taps(600, ofdm_zc_short_cp)
    symbol_4 = gen_payload(ofdm_zc_short_cp, payloads[3])
    zc_seqs_147, _ = create_correlat_taps(147, ofdm_zc_short_cp)
    symbol_6 = gen_payload(ofdm_zc_short_cp, payloads[4])
    symbol_7 = gen_payload(ofdm_zc_short_cp, payloads[5])
    symbol_8 = gen_payload(ofdm_zc_long_cp, payloads[6])

    dummy_symbol = create_dummy(8192, 0.000001)
    ofdm_frame = np.hstack([symbol_2, symbol_2, symbol_2, zc_seqs_600, symbol_4, zc_seqs_147, symbol_6, symbol_7, symbol_8])
    print(len(ofdm_frame))
    ts = 1.0 / sample_rate

    rx_data1 = add_cfo(ofdm_frame, 8e6, ts)
    rx_data2 = add_cfo(ofdm_frame, -8e6, ts)
    rx_data3 = add_cfo(ofdm_frame, 0e6, ts)

    # rx_data1 = np.hstack([dummy_symbol, dummy_symbol, rx_data1, np.zeros(len(symbol_4)), np.zeros(len(symbol_4))])
    # rx_data2 = np.hstack([dummy_symbol, dummy_symbol, rx_data2, np.zeros(len(symbol_4)), np.zeros(len(symbol_4))])
    # rx_data3 = np.hstack([dummy_symbol, dummy_symbol, rx_data3, np.zeros(len(symbol_4)), np.zeros(len(symbol_4))])

    scale = 32768 * 4
    rx_data1 = rx_data1 * scale
    rx_data2 = rx_data2 * scale
    rx_data3 = rx_data3 * scale
    return rx_data1.astype(np.complex64), rx_data2.astype(np.complex64), rx_data3.astype(np.complex64)


def generate_tone(sample_rate, tone_hz=500e3):
    fs = int(sample_rate)
    n = 2 ** 16
    t = np.arange(0, n) / float(fs)
    i0 = np.cos(2 * np.pi * t * tone_hz) * 2 ** 12
    q0 = np.sin(2 * np.pi * t * tone_hz) * 2 ** 12
    return (i0 + 1j * q0).astype(np.complex64)


class SdrGuiApp:
    def __init__(self, root):
        self.root = root
        self.root.title("Pluto TX GUI")
        self.sdr = None
        self.waveform = None

        self.ip = tk.StringVar(value="192.168.2.1")
        self.center_freq_mhz = tk.DoubleVar(value=2400.0)
        self.sample_rate_msps = tk.DoubleVar(value=15.36)
        self.bandwidth_mhz = tk.DoubleVar(value=15.36)
        self.tx_gain_db = tk.IntVar(value=0)
        self.signal_type = tk.StringVar(value="OFDM (0 CFO)")
        self.tone_hz = tk.DoubleVar(value=500e3)

        self._build_ui()

    def _build_ui(self):
        pad = {"padx": 6, "pady": 4}

        frm = ttk.Frame(self.root)
        frm.pack(fill="both", expand=True, **pad)

        ttk.Label(frm, text="IP").grid(row=0, column=0, sticky="w", **pad)
        ttk.Entry(frm, textvariable=self.ip, width=16).grid(row=0, column=1, sticky="w", **pad)
        ttk.Button(frm, text="Connect", command=self.connect).grid(row=0, column=2, **pad)
        ttk.Button(frm, text="Disconnect", command=self.disconnect).grid(row=0, column=3, **pad)

        ttk.Label(frm, text="Center Freq (MHz)").grid(row=1, column=0, sticky="w", **pad)
        ttk.Entry(frm, textvariable=self.center_freq_mhz, width=16).grid(row=1, column=1, sticky="w", **pad)
        ttk.Label(frm, text="Sample Rate (MSps)").grid(row=2, column=0, sticky="w", **pad)
        ttk.Entry(frm, textvariable=self.sample_rate_msps, width=16).grid(row=2, column=1, sticky="w", **pad)
        ttk.Label(frm, text="Bandwidth (MHz)").grid(row=3, column=0, sticky="w", **pad)
        ttk.Entry(frm, textvariable=self.bandwidth_mhz, width=16).grid(row=3, column=1, sticky="w", **pad)
        ttk.Label(frm, text="TX Gain (dB)").grid(row=4, column=0, sticky="w", **pad)
        ttk.Entry(frm, textvariable=self.tx_gain_db, width=16).grid(row=4, column=1, sticky="w", **pad)

        ttk.Label(frm, text="Signal Type").grid(row=5, column=0, sticky="w", **pad)
        ttk.Combobox(frm, textvariable=self.signal_type, values=[
            "OFDM (+8MHz CFO)",
            "OFDM (-8MHz CFO)",
            "OFDM (0 CFO)",
            "Tone"
        ], state="readonly", width=16).grid(row=5, column=1, sticky="w", **pad)

        ttk.Label(frm, text="Tone Hz").grid(row=6, column=0, sticky="w", **pad)
        ttk.Entry(frm, textvariable=self.tone_hz, width=16).grid(row=6, column=1, sticky="w", **pad)

        ttk.Button(frm, text="Generate Waveform", command=self.generate_waveform).grid(row=7, column=0, **pad)
        ttk.Button(frm, text="Apply Settings", command=self.apply_settings).grid(row=7, column=1, **pad)
        ttk.Button(frm, text="Start TX", command=self.start_tx).grid(row=8, column=0, **pad)
        ttk.Button(frm, text="Stop TX", command=self.stop_tx).grid(row=8, column=1, **pad)

    def connect(self):
        if self.sdr is not None:
            return
        try:
            self.sdr = adi.Pluto(f"ip:{self.ip.get()}")
            self.sdr.gain_control_mode_chan0 = "manual"
            self.sdr.rx_hardwaregain_chan0 = 60
            messagebox.showinfo("Connected", "Connected to Pluto")
        except Exception as e:
            self.sdr = None
            messagebox.showerror("Error", str(e))

    def disconnect(self):
        self.stop_tx()
        self.sdr = None

    def apply_settings(self):
        if self.sdr is None:
            self.connect()
        if self.sdr is None:
            return
        try:
            center_freq = int(self.center_freq_mhz.get() * 1e6)
            sample_rate = int(self.sample_rate_msps.get() * 1e6)
            bandwidth = int(self.bandwidth_mhz.get() * 1e6)
            tx_gain = int(self.tx_gain_db.get())

            self.sdr.sample_rate = sample_rate
            self.sdr.rx_rf_bandwidth = bandwidth
            self.sdr.tx_rf_bandwidth = bandwidth
            self.sdr.tx_lo = center_freq
            self.sdr.rx_lo = center_freq
            self.sdr.tx_hardwaregain_chan0 = tx_gain
            self.sdr.tx_buffer_size = int(2 ** 18)
        except Exception as e:
            messagebox.showerror("Error", str(e))

    def generate_waveform(self):
        try:
            sample_rate = float(self.sample_rate_msps.get()) * 1e6
            sig = self.signal_type.get()
            if sig == "Tone":
                tone = float(self.tone_hz.get())
                self.waveform = generate_tone(sample_rate, tone)
            else:
                r1, r2, r3 = generate_ofdm_frames(sample_rate)
                if sig == "OFDM (+8MHz CFO)":
                    self.waveform = r1
                elif sig == "OFDM (-8MHz CFO)":
                    self.waveform = r2
                else:
                    self.waveform = r3
            messagebox.showinfo("Waveform", "Waveform generated")
        except Exception as e:
            messagebox.showerror("Error", str(e))

    def start_tx(self):
        if self.sdr is None:
            self.connect()
        if self.sdr is None:
            return
        if self.waveform is None:
            self.generate_waveform()
        if self.waveform is None:
            return
        try:
            self.sdr.tx_cyclic_buffer = True
            self.sdr.tx(self.waveform)
        except Exception as e:
            messagebox.showerror("Error", str(e))

    def stop_tx(self):
        if self.sdr is None:
            return
        try:
            self.sdr.tx_destroy_buffer()
            self.sdr.tx_cyclic_buffer = False
        except Exception:
            pass


def main():
    root = tk.Tk()
    app = SdrGuiApp(root)
    root.mainloop()


if __name__ == "__main__":
    main()
