#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
import sys
from matplotlib.ticker import ScalarFormatter, LogLocator

# ==================== Config ====================
CSV_PATH   = sys.argv[1] if len(sys.argv) > 1 else "benchmark_results_party1.csv"
OUT_PDF    = "invariant_property.pdf"

POINT_COLOR = "purple"
LINE_COLOR  = "#1f77b4"

ADD_REG_LINE = False   # set True to draw y = m x + b and show R^2
MATCH_Y_LIMITS = True  # force the same y-range on both panels

FONTSIZE_LABEL = 30
FONTSIZE_TICKS = 25
FONTSIZE_TITLE = 18

plt.rcParams.update({
    "font.family": "serif",
    "font.serif": ["Times", "STIX", "DejaVu Serif"],  # robust fallback
    "mathtext.fontset": "stix",
    "font.size": 14,
})

# ==================== Helpers ====================
def prepare_xy(df, size_col, time_col, deg_col="degree"):
    n = len(df)
    deg_raw = df[deg_col] if deg_col in df.columns else pd.Series([np.nan] * n)
    size_raw = df[size_col] if size_col in df.columns else pd.Series([np.nan] * n)
    y_raw = df[time_col] if time_col in df.columns else pd.Series([np.nan] * n)

    deg  = pd.to_numeric(deg_raw, errors="coerce")
    size = pd.to_numeric(size_raw, errors="coerce")
    y    = pd.to_numeric(y_raw, errors="coerce")

    mask = ~(deg.isna() | size.isna() | y.isna())
    x = (size[mask] * deg[mask]).to_numpy()
    y = y[mask].to_numpy()

    good = np.isfinite(x) & np.isfinite(y) & (x > 0)
    return x[good], y[good]

def add_scatter(ax, x, y, xlabel, title=None):
    ax.scatter(x, y, s=34, marker="o", linewidths=0, alpha=0.75, color=POINT_COLOR)
    ax.set_xlabel(xlabel, fontsize=FONTSIZE_LABEL, fontfamily="Times New Roman")
    # Axes labels/ticks
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel(xlabel, fontsize=FONTSIZE_LABEL)
    ax.tick_params(axis="both", which="both", labelsize=FONTSIZE_TICKS)
    ax.tick_params(axis="both", which="both", labelsize=FONTSIZE_TICKS)
    # Clean x scientific formatter (for log it still formats tick labels nicely)
    sf = ScalarFormatter(useMathText=True)
    # sf.set_powerlimits((-3, 3))
    # sf.set_useOffset(False)
    # ax.xaxis.set_major_formatter(sf)

    # Grid (log-friendly)
    # ax.xaxis.set_major_locator(LogLocator(base=10.0))
    # ax.yaxis.set_major_locator(LogLocator(base=10.0))
    ax.grid(True, which="major", linestyle="--", alpha=0.45)

    # De-clutter spines
    for spine in ("top", "right"):
        ax.spines[spine].set_visible(False)

    # if title:
    #     ax.set_title(title, fontsize=FONTSIZE_TITLE, pad=6)

def add_regression(ax, x, y):
    # simple OLS on the raw (x, y); on log-log you might prefer OLS in log-space
    m, b = np.polyfit(x, y, 1)
    y_hat = m * x + b
    ss_res = np.sum((y - y_hat) ** 2)
    ss_tot = np.sum((y - y.mean()) ** 2)
    r2 = 1 - ss_res / ss_tot if ss_tot > 0 else np.nan

    # Draw line across x-range
    xs = np.linspace(x.min(), x.max(), 200)
    ys = m * xs + b
    ax.plot(xs, ys, linestyle="--", linewidth=2.0, color=LINE_COLOR)

    # Small annotation
    ax.text(
        0.02, 0.98,
        f"y = {m:.2e}·x + {b:.2e}\n$R^2$ = {r2:.3f}",
        transform=ax.transAxes,
        ha="left", va="top",
        fontsize=11,
        bbox=dict(boxstyle="round,pad=0.25", facecolor="white", alpha=0.7, lw=0)
    )

# ==================== Main ====================
def main():
    df = pd.read_csv(CSV_PATH)
    df.columns = df.columns.str.strip()

    # Derive size columns for this CSV format if not already present
    if "property_commit_size" not in df.columns:
        prop_and = pd.to_numeric(df.get("property_and"), errors="coerce")
        prop_latch = pd.to_numeric(df.get("property_latch"), errors="coerce")
        df["property_commit_size"] = prop_and.fillna(0) + prop_latch.fillna(0)
    if "invariant_commit_size" not in df.columns:
        # Best available proxy in benchmark_results_party1.csv
        df["invariant_commit_size"] = pd.to_numeric(df.get("lemma_size"), errors="coerce")

    # Prepare data
    x_prop, y_prop = prepare_xy(df, "property_commit_size",   "online_commit_property_time")
    x_inv,  y_inv  = prepare_xy(df, "invariant_commit_size",  "online_commit_invariant_time")

    if len(x_prop) < 2 or len(x_inv) < 2:
        raise RuntimeError("Not enough valid rows to plot in one or both panels.")

    # Figure with two panels
    fig, (axL, axR) = plt.subplots(1, 2, figsize=(20, 6), constrained_layout=True)

    # Left: Property
    add_scatter(axL, x_prop, y_prop,
                xlabel=r"Property Size $\times$ Maximal Clause Width")
    # Right: Invariant
    add_scatter(axR, x_inv, y_inv,
                xlabel=r"Invariant Size $\times$ Maximal Clause Width")

    # # Shared Y label centered between subplots
    fig.text(-0.015, 0.5, "Encoding Time (s)", va="center", rotation="vertical", fontsize=FONTSIZE_LABEL,fontfamily='Times New Roman')

    # Optionally match y-limits for visual comparability
    # if MATCH_Y_LIMITS:
    #     y_min = min(axL.get_ylim()[0], axR.get_ylim()[0])
    #     y_max = max(axL.get_ylim()[1], axR.get_ylim()[1])
    #     axL.set_ylim(y_min, y_max)
    #     axR.set_ylim(y_min, y_max)

    # Optional regression overlays
    if ADD_REG_LINE:
        add_regression(axL, x_prop, y_prop)
        add_regression(axR, x_inv,  y_inv)

    # Save
    fig.savefig(OUT_PDF, bbox_inches="tight")
    # fig.savefig(OUT_PNG, dpi=300, bbox_inches="tight")
    print(f"Saved: {OUT_PDF}")

if __name__ == "__main__":
    main()