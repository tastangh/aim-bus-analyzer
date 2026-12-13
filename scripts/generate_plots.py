#!/usr/bin/env python3
"""Generate MIL-STD-1553B bus utilization and RT traffic visual from C++ CLI output."""
import csv
import io
import subprocess
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "build" / "aim_bus_analyzer_cli"
ASSETS = ROOT / "docs" / "assets"
ASSETS.mkdir(parents=True, exist_ok=True)


def main() -> None:
    plt.rcParams["font.family"] = "DejaVu Sans"

    out = subprocess.check_output([str(BIN), "--simulate-csv"], text=True)
    rows = list(csv.DictReader(io.StringIO(out)))

    bus_time = defaultdict(float)
    rt_time_a = defaultdict(float)
    rt_time_b = defaultdict(float)
    for r in rows:
        dur = float(r["duration_us"])
        bus = r["bus"]
        rt = int(r["rt"])
        bus_time[bus] += dur
        if bus == "A":
            rt_time_a[rt] += dur / 1000.0
        else:
            rt_time_b[rt] += dur / 1000.0

    rts = sorted(set(rt_time_a.keys()) | set(rt_time_b.keys()))
    a_vals = [rt_time_a[rt] for rt in rts]
    b_vals = [rt_time_b[rt] for rt in rts]

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11.5, 4.6), dpi=160)

    x = np.arange(len(rts))
    w = 0.36
    ax1.bar(x - w / 2, a_vals, width=w, label="Bus A (Nominal)", color="#4c78a8")
    ax1.bar(x + w / 2, b_vals, width=w, label="Bus B (Redundant)", color="#f58518")
    ax1.set_xticks(x)
    ax1.set_xticklabels([f"RT {rt}" for rt in rts])
    ax1.set_ylabel("Active Bus Time per 100 ms Frame (ms)")
    ax1.set_title("Per-RT Bus Occupancy (1 Mbps MIL-STD-1553B)")
    ax1.legend()
    ax1.grid(axis="y", linestyle="--", alpha=0.45)

    # Right: Command Word & Status Word 16-bit field map + Bus utilization bars
    util_a = 100.0 * bus_time["A"] / 100000.0
    util_b = 100.0 * bus_time["B"] / 100000.0
    bars = ax2.bar(["Bus A\n(Nominal)", "Bus B\n(Redundant)"], [util_a, util_b], color=["#4c78a8", "#f58518"], width=0.45)
    for b, v in zip(bars, [util_a, util_b]):
        ax2.text(b.get_x() + b.get_width() / 2.0, v + 0.8, f"{v:.2f}%", ha="center", va="bottom", fontsize=10)
    ax2.axhline(50.0, color="#d62728", linestyle="--", lw=1.2, label="50% Avionics Margin Limit")
    ax2.set_ylabel("Bus Utilization (%)")
    ax2.set_ylim(0, 62)
    ax2.set_title("100 ms Minor Frame Bus Utilization")
    ax2.legend(loc="upper right")
    ax2.grid(axis="y", linestyle="--", alpha=0.45)

    fig.tight_layout()
    fig.savefig(ASSETS / "mil1553-bus-analysis.png", bbox_inches="tight")
    plt.close(fig)


if __name__ == "__main__":
    main()
