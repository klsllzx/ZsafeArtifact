#!/usr/bin/env python3
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter, LogLocator
from matplotlib.colors import LogNorm
import sys

# ---------- config ----------
CSV = sys.argv[1] if len(sys.argv) > 1 else "benchmark_results_party1.csv"
OUT = "bubble_final.pdf"
EXACTLY_THREE = True  # keep exactly 3 annotations (choose larger of max Step/Base)

plt.rcParams.update({
    "font.family": "serif",
    "font.serif": ["Times New Roman", "Times", "STIX", "DejaVu Serif"],
    "mathtext.fontset": "stix",
    "font.size": 14
})

def pow10_fmt(v, _):
    if v <= 0 or not np.isfinite(v):
        return ""
    exp = int(np.round(np.log10(v)))
    return rf"$10^{{{exp}}}$"

# ---------- load ----------
df = pd.read_csv(CSV)
df.columns = df.columns.str.strip()

deg    = pd.to_numeric(df.get("degree"),                                errors="coerce")
# circles (transition proof)
t_size = pd.to_numeric(df.get("trans_inv_neg_inv_primeproof_size"),     errors="coerce")
t_ram  = pd.to_numeric(df.get("trans_inv_neg_inv_primeproof_ram"),      errors="coerce")
# triangles (init proof)
i_size = pd.to_numeric(df.get("init_neg_invproof_size"),                errors="coerce")
i_ram  = pd.to_numeric(df.get("init_neg_invproof_ram"),                 errors="coerce")
# colors (use total base/step cost)
base_cost_input = pd.to_numeric(df.get("base_cost_input"), errors="coerce")
base_cost_access = pd.to_numeric(df.get("base_cost_access"), errors="coerce")
base_cost_resolve = pd.to_numeric(df.get("base_cost_resolve"), errors="coerce")
step_cost_input = pd.to_numeric(df.get("step_cost_input"), errors="coerce")
step_cost_access = pd.to_numeric(df.get("step_cost_access"), errors="coerce")
step_cost_resolve = pd.to_numeric(df.get("step_cost_resolve"), errors="coerce")

t_step = step_cost_input + step_cost_access + step_cost_resolve  # circles color
t_base = base_cost_input + base_cost_access + base_cost_resolve  # triangles color

# design names (fallback if missing)
if "design_name" in df.columns:
    names_all = df["design_name"].astype(str)
else:
    names_all = pd.Series([f"row_{i}" for i in range(len(df))])

# ---------- masks ----------
m_circ = (~deg.isna() & ~t_size.isna() & ~t_ram.isna() & ~t_step.isna() &
          np.isfinite(deg) & np.isfinite(t_size) & np.isfinite(t_ram) & np.isfinite(t_step) &
          (deg > 0) & (t_size > 0) & (t_ram > 0) & (t_step > 0))

m_tri  = (~deg.isna() & ~i_size.isna() & ~i_ram.isna() & ~t_base.isna() &
          np.isfinite(deg) & np.isfinite(i_size) & np.isfinite(i_ram) & np.isfinite(t_base) &
          (deg > 0) & (i_size > 0) & (i_ram > 0) & (t_base > 0))

# ---------- data ----------
# x
x_c = (t_size[m_circ] * deg[m_circ]).to_numpy()
x_t = (i_size[m_tri] * deg[m_tri]).to_numpy()
# y = (RAM - size) * degree
y_c = ((t_ram[m_circ] - t_size[m_circ]) * deg[m_circ]).to_numpy()
y_t = ((i_ram[m_tri] - i_size[m_tri]) * deg[m_tri]).to_numpy()
# colors
c_c = t_step[m_circ].to_numpy()
c_t = t_base[m_tri].to_numpy()
# names (aligned)
names_c = names_all[m_circ].to_numpy()
names_t = names_all[m_tri].to_numpy()

# ---------- shared color normalization ----------
c_all = np.concatenate([c_c, c_t]) if (c_c.size and c_t.size) else (c_c if c_c.size else c_t)
c_lo, c_hi = float(np.min(c_all)), float(np.max(c_all))
if np.isclose(c_lo, c_hi):
    c_hi = c_lo * 10.0
norm = LogNorm(vmin=c_lo, vmax=c_hi)

# ---------- plot ----------
fig, ax = plt.subplots(figsize=(10, 6))

# layer 1: circles (Step check time) — use one colormap for both for true comparability
sc_circ = ax.scatter(
    x_c, y_c, s=100, marker='o', linewidths=0, alpha=0.85,
    c=c_c, cmap="plasma", norm=norm, label="Step Check"
)

# layer 2: triangles (Base check time) — same cmap & norm
sc_tri = ax.scatter(
    x_t, y_t, s=120, marker='^', linewidths=0, alpha=0.9,
    c=c_t, cmap="plasma", norm=norm, label="Base Check"
)

# log–log axes (ensure y > 0 for log)
ax.set_xscale("log")
ax.set_yscale("log")
for axis in (ax.xaxis, ax.yaxis):
    axis.set_major_locator(LogLocator(base=10.0))
    axis.set_major_formatter(FuncFormatter(pow10_fmt))

ax.set_xlabel(r"Proof Size $\times$ Maximal Clause Width", fontsize=30, fontfamily="Times New Roman")
ax.set_ylabel(r"Formula Size $\times$ Maximal Clause Width", fontsize=20, fontfamily="Times New Roman")
ax.tick_params(axis='x', labelsize=25)
ax.tick_params(axis='y', labelsize=25)

ax.grid(True, which='major', linestyle='--', linewidth=0.7, alpha=0.5)
ax.grid(False, which='minor')
for spine in ("top", "right"):
    ax.spines[spine].set_visible(False)

# shared colorbar
cbar = plt.colorbar(sc_circ, ax=ax, format=FuncFormatter(pow10_fmt))
cbar.set_label("Time (s)", fontsize=20, fontfamily="Times New Roman")
cbar.ax.tick_params(labelsize=20)

ax.legend(loc="upper left", frameon=True, fontsize=18)
# ---------- annotations ----------
def annotate(ax, x0, y0, label, dx=10, dy=10):
    ax.annotate(
        label, xy=(x0, y0), xycoords="data", xytext=(dx, dy), textcoords="offset points",
        fontsize=18, color="black",
        arrowprops=dict(arrowstyle="->", lw=1.0, color="black"),
        bbox=dict(boxstyle="round,pad=0.2", fc="white", ec="none", alpha=0.65),
        zorder=5
    )
def clean_name(name: str) -> str:
    return name.replace("_design", "")
# 1) maximum Step check (circles)
if c_c.size:
    idx_step_max = np.argmax(c_c)
    annotate(ax, x_c[idx_step_max], y_c[idx_step_max],
             clean_name(names_c[idx_step_max]), dx=-30, dy=-30)

# 2) maximum Base check (triangles)
if c_t.size:
    idx_base_max = np.argmax(c_t)
    annotate(ax, x_t[idx_base_max], y_t[idx_base_max],
             clean_name(names_t[idx_base_max]), dx=12, dy=-20)
# -------- annotate point near (x≈1e1, y≈1e7) in log space --------
target_x, target_y = 1e1, 1e7   # you wrote 1^7; assuming you mean 10^7

# combine both layers
x_all = np.concatenate([x_c, x_t])
y_all = np.concatenate([y_c, y_t])
names_all_used = np.concatenate([names_c, names_t])
shapes_all = np.array(["circle"] * len(x_c) + ["triangle"] * len(x_t))

# keep only valid positive points (log scale requirement)
valid = (x_all > 0) & (y_all > 0)
xv, yv = x_all[valid], y_all[valid]
names_v = names_all_used[valid]
shapes_v = shapes_all[valid]

if xv.size:
    dx = np.log10(xv) - np.log10(target_x)
    dy = np.log10(yv) - np.log10(target_y)
    idx = np.argmin(dx*dx + dy*dy)

    ax.annotate(
        clean_name(names_v[idx]),
        xy=(xv[idx], yv[idx]),
        xycoords="data",
        xytext=(14, 12), textcoords="offset points",
        fontsize=18, color="black",
        arrowprops=dict(arrowstyle="->", lw=1.0, color="black"),
        bbox=dict(boxstyle="round,pad=0.2", fc="white", ec="none", alpha=0.65),
        zorder=6
    )

# # find point with min x, then among those pick max y
# idx_ul = np.argmin(x_all)
# cand = np.where(np.isclose(x_all, x_all[idx_ul]))[0]
# idx_ul = cand[np.argmax(y_all[cand])]

# annotate(ax, x_all[idx_ul], y_all[idx_ul],
#          f"{names_all_used[idx_ul]} ({shapes_all[idx_ul]})\nupper-left", dx=-70, dy=10)
fig.tight_layout()
fig.savefig(OUT, dpi=300, bbox_inches="tight")
print(f"Saved {OUT}")