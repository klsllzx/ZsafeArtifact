#!/usr/bin/env python3
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from matplotlib.ticker import PercentFormatter
from matplotlib.colors import Normalize
from matplotlib.cm import get_cmap, ScalarMappable
import sys

# ======== Config ========
CSV_PATH = sys.argv[1] if len(sys.argv) > 1 else "benchmark_results_party1.csv"
COL_BASE_PARTS = ["base_cost_input", "base_cost_access", "base_cost_resolve"]
COL_STEP_PARTS = ["step_cost_input", "step_cost_access", "step_cost_resolve"]
COL_PROP = "online_commit_property_time"
COL_AAG  = "online_commit_aag_time"
COL_INV  = "online_commit_invariant_time"
COL_NAME = "design_name"
COL_DESIGN_AND = "design_and"
COL_DESIGN_LATCH = "design_latch"

OUT = "basestep_final.pdf"

# Colors (paper-friendly)
COLOR_BASE = "#2ca02c"   # green
COLOR_STEP = "#9467bd"   # purple
COLOR_PROP = "#1f77b4"   # blue
COLOR_AAG  = "#ff7f0e"   # orange
COLOR_INV  = "#d62728"   # red
SIZE_CMAP  ="viridis_r"   # colormap for size-based tick colors

# Fonts
plt.rcParams.update({
    "font.family": "serif",
    "font.serif": ["Times New Roman", "Times", "STIX", "DejaVu Serif"],
    "font.size": 12,
    "mathtext.fontset": "stix",
    "mathtext.rm": "Times New Roman"
})

# ======== Load & clean ========
df = pd.read_csv(CSV_PATH)
df.columns = df.columns.str.strip()

# Coerce numeric
for c in [*COL_BASE_PARTS, *COL_STEP_PARTS, COL_PROP, COL_AAG, COL_INV, COL_DESIGN_AND, COL_DESIGN_LATCH]:
    if c in df.columns:
        df[c] = pd.to_numeric(df[c], errors="coerce")

# Derived totals
missing_base = [c for c in COL_BASE_PARTS if c not in df.columns]
missing_step = [c for c in COL_STEP_PARTS if c not in df.columns]
if missing_base or missing_step:
    raise KeyError(f"Missing required base/step cost columns. Missing base={missing_base}, missing step={missing_step}")

df["__base_cost_total__"] = df[COL_BASE_PARTS].sum(axis=1)
df["__step_cost_total__"] = df[COL_STEP_PARTS].sum(axis=1)
df["__design_size__"] = df[COL_DESIGN_AND].fillna(0) + df[COL_DESIGN_LATCH].fillna(0)

# Drop invalid rows
df = df.dropna(subset=["__base_cost_total__", "__step_cost_total__", COL_PROP, COL_AAG, COL_INV, "__design_size__"])

# Names
if COL_NAME in df.columns:
    names = (
        df[COL_NAME].astype(str)
        .str.replace(r"_design$", "", regex=True)
        .str.strip()
        .tolist()
    )
else:
    names = [f"#{i+1}" for i in range(len(df))]

# Values & totals
base_val = df["__base_cost_total__"].to_numpy()
step_val = df["__step_cost_total__"].to_numpy()
prop_val = df[COL_PROP].to_numpy()
aag_val  = df[COL_AAG].to_numpy()
size_val = df["__design_size__"].to_numpy()
inv_val  = df[COL_INV].to_numpy()

total_val = base_val + step_val + prop_val + aag_val + inv_val
valid_mask = total_val > 0
base_val, step_val, prop_val, aag_val, inv_val, total_val, size_val = (
    base_val[valid_mask],
    step_val[valid_mask],
    prop_val[valid_mask],
    aag_val[valid_mask],
    inv_val[valid_mask],
    total_val[valid_mask],
    size_val[valid_mask],
)
names = [n for n, m in zip(names, valid_mask) if m]

# Percentages
base_pct = (base_val / total_val) * 100.0
step_pct = (step_val / total_val) * 100.0
prop_pct = (prop_val / total_val) * 100.0
aag_pct  = (aag_val  / total_val) * 100.0
inv_pct  = (inv_val  / total_val) * 100.0

# ======== Sort (by Base% descending) ========
order = np.argsort(total_val)  # ascending
names     = [names[i] for i in order]
base_pct  = base_pct[order]
step_pct  = step_pct[order]
prop_pct  = prop_pct[order]
aag_pct   = aag_pct[order]
base_val  = base_val[order]
step_val  = step_val[order]
prop_val  = prop_val[order]
aag_val   = aag_val[order]
total_val = total_val[order]
size_val  = size_val[order]   # keep sizes aligned with sorted order
inv_pct   = inv_pct[order]
inv_val   = inv_val[order]

# ======== Plot (VERTICAL stacked bars) ========
x = np.arange(len(names))
fig_w = min(16, max(8, 0.40 * len(names)))
fig, ax = plt.subplots(figsize=(fig_w, 6))

# cleaner frame
ax.spines["top"].set_visible(False)
ax.spines["right"].set_visible(False)

# stack 4 segments
ax.bar(x, base_pct, color=COLOR_BASE, label="Base Check")
ax.bar(x, step_pct, bottom=base_pct, color=COLOR_STEP, label="Step Check")
ax.bar(x, prop_pct, bottom=base_pct + step_pct, color=COLOR_PROP, label="Property Encoding")
ax.bar(x, aag_pct,  bottom=base_pct + step_pct + prop_pct, color=COLOR_AAG,  label="Design Encoding")
ax.bar(x, inv_pct,  bottom=base_pct + step_pct + prop_pct + aag_pct, color=COLOR_INV, label="Invariant Encoding")

ax.set_xlim(-0.6, len(names) - 0.4)

# Headroom for labels (keep top of axis <= ~116% so 120% ticks don't appear)
text_y = 108
ax.set_ylim(0, max(112, text_y + 4))

ax.set_ylabel("Percentage (%)", fontsize=25)
# ax.set_xlabel("Instance Name", fontsize=20)

ax.set_xticks(x)
ax.set_xticklabels(names, rotation=45, ha="right", fontsize=10)
ax.yaxis.set_major_formatter(PercentFormatter(100, decimals=0))

ax.grid(True, axis="y", alpha=0.3)
ax.set_axisbelow(True)

# Legend centered above
ax.legend(
    loc="lower center",
    bbox_to_anchor=(0.5, 1.02),
    ncol=5,
    frameon=False,
    fontsize=12
)

# ======== Annotations (percent labels inside bars) ========
MIN_SEG_FOR_LABEL = 6.0
for i, (bp, sp, pp, ap, ip) in enumerate(zip(base_pct, step_pct, prop_pct, aag_pct, inv_pct)):
    if bp >= MIN_SEG_FOR_LABEL:
        ax.text(i, bp/2, f"{bp:.1f}%", rotation=90, ha="center", va="center",
                color="white", fontsize=9, fontweight="bold")
    if sp >= MIN_SEG_FOR_LABEL:
        ax.text(i, bp + sp/2, f"{sp:.1f}%", rotation=90, ha="center", va="center",
                color="white", fontsize=9, fontweight="bold")
    if pp >= MIN_SEG_FOR_LABEL:
        ax.text(i, bp + sp + pp/2, f"{pp:.1f}%", rotation=90, ha="center", va="center",
                color="white", fontsize=9, fontweight="bold")
    if ap >= MIN_SEG_FOR_LABEL:
        ax.text(i, bp + sp + pp + ap/2, f"{ap:.1f}%", rotation=90, ha="center", va="center",
                color="white", fontsize=9, fontweight="bold")
    if ip >= MIN_SEG_FOR_LABEL:
        ax.text(i, bp + sp + pp + ap + ip/2, f"{ip:.1f}%", rotation=90, ha="center", va="center",
                color="white", fontsize=9, fontweight="bold")

# # ======== Top-10 total time in red + connector ========
top10_idx = np.argsort(-total_val)[:10]
top10_set = set(top10_idx)
bottom10_idx = np.argsort(total_val)[:10]      # smallest 10 (fast)
bottom10_set = set(bottom10_idx)

LABEL_OFFSET_PT = 10  # offset in points above bar top
for i, (bp, sp, pp, ap, ip, tot) in enumerate(zip(base_pct, step_pct, prop_pct, aag_pct, inv_pct, total_val)):
    if i in top10_set:
        label_color = "red"           # slowest 10
    elif i in bottom10_set:
        label_color = "dodgerblue"    # fastest 10
    else:
        label_color = "black"
    bar_top = bp + sp + pp + ap + ip
    ax.annotate(
        f"{tot:.1f}s",
        xy=(i, bar_top),
        xytext=(1, LABEL_OFFSET_PT),
        textcoords="offset points",
        ha="center", va="bottom",
        fontsize=9,
        color="black",
        rotation=90,
        arrowprops=dict(arrowstyle='-', color='gray', lw=0.8)
    )

# ======== Color x-tick labels by log10(Design_Size) ========
size = np.asarray(size_val, dtype=float)
size_safe = np.where(size > 0, size, np.nan)
size_log = np.log10(size_safe)

finite = np.isfinite(size_log)
if finite.any():
    vmin, vmax = float(np.nanmin(size_log[finite])), float(np.nanmax(size_log[finite]))
    norm = Normalize(vmin=vmin, vmax=vmax)
    cmap = get_cmap(SIZE_CMAP)

    # Map each tick to a color (fallback to mid-gray if size is invalid)
    tick_colors = []
    for s in size_log:
        if np.isfinite(s):
            tick_colors.append(cmap(norm(s)))
        else:
            tick_colors.append((0.5, 0.5, 0.5, 1.0))

    for lbl, c in zip(ax.get_xticklabels(), tick_colors):
        lbl.set_color(c)

    # Small colorbar to explain tick colors
    sm = ScalarMappable(norm=norm, cmap=cmap)
    sm.set_array([])
    cbar = plt.colorbar(sm, ax=ax, pad=0.015, fraction=0.04)
    cbar.set_label("Design Size (log10)", fontsize=16)

plt.tight_layout()
plt.savefig(OUT, dpi=300, bbox_inches="tight")
print(f"Saved: {OUT}")