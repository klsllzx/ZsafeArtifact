#!/usr/bin/env python3
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import sys
from matplotlib.colors import LogNorm

# ======== Config ========
CSV_PATH = sys.argv[1] if len(sys.argv) > 1 else "benchmark_results_party1.csv"  # change to your CSV path
OUT_PDF_LOG    = "online_design_commit.pdf"

# Column names
COL_YTIME = "online_commit_aag_time"
COL_AND   = "design_and"
COL_LATCH = "design_latch"
COL_DEGREE = "degree"



# ======== Load CSV ========
df = pd.read_csv(CSV_PATH)
df.columns = df.columns.str.strip()

# Convert columns to numeric
time   = pd.to_numeric(df.get(COL_YTIME), errors="coerce")
and_   = pd.to_numeric(df.get(COL_AND),   errors="coerce")
latch  = pd.to_numeric(df.get(COL_LATCH), errors="coerce")
degree = pd.to_numeric(df.get(COL_DEGREE),errors="coerce")

# Filter valid rows
mask = (
    time.notna() & and_.notna() & latch.notna() & degree.notna() &
    np.isfinite(time) & np.isfinite(and_) & np.isfinite(latch) & np.isfinite(degree)
)
dfv = df.loc[mask, [COL_YTIME, COL_AND, COL_LATCH, COL_DEGREE]].copy()

# ======== Prepare data
x_sum = dfv[COL_AND] + dfv[COL_LATCH]  # X-axis for both plots
y_deg = dfv[COL_DEGREE]                # Y-axis
c_time = dfv[COL_YTIME]                # Color

# ======== Plot 1: Linear scale scatter ========


# ======== Plot 2: Log–log scale scatter ========
# Keep only positive values for log scaling
mask_log = (x_sum > 0) & (y_deg > 0) & (c_time > 0)
x_sum_log = x_sum[mask_log]
y_deg_log = y_deg[mask_log]
c_time_log = c_time[mask_log]

fig, ax = plt.subplots(figsize=(10, 6))
sc = ax.scatter(
    x_sum_log, y_deg_log, 
    c=c_time_log, cmap="viridis",
    norm=LogNorm(vmin=c_time_log.min(), vmax=c_time_log.max()),
    s=50, alpha=0.8
)
cb = fig.colorbar(sc, ax=ax)
cb.set_label("Design Encoding Time (s)", fontsize=30,fontfamily="Times New Roman")
cb.ax.tick_params(labelsize=18)  # size
ax.set_xscale("log")
ax.set_yscale("log")

ax.set_xlabel("Design Size",fontsize = 30,fontfamily="Times New Roman")
ax.set_ylabel("Maximum Clause Width",fontsize = 30,fontfamily="Times New Roman")
ax.tick_params(axis='x', labelsize=25)  # x-axis tick label size
ax.tick_params(axis='y', labelsize=25)  # y-axis tick label size
ax.grid(True, which='major', linestyle='--', linewidth=0.7, alpha=0.5)
ax.grid(False, which='minor')  # disable minor gridlines


fig.tight_layout()
fig.savefig(OUT_PDF_LOG, bbox_inches="tight")
plt.close(fig)


print(f"[Saved] {OUT_PDF_LOG}")