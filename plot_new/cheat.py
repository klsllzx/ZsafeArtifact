#!/usr/bin/env python3
import argparse
from pathlib import Path
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

def parse_args() -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Plot cheat probability per design from a hint/cheat CSV.")
    p.add_argument(
        "csv",
        nargs="?",
        default="benchmark_results_party2_8_19_prob.csv",
        help="Input CSV path (must contain columns: design_name, cheat_prob)",
    )
    p.add_argument(
        "--out",
        default="design_vs_cheat_prob_log.pdf",
        help="Output figure path (PDF/PNG/etc).",
    )
    p.add_argument(
        "--sort",
        choices=["asc", "desc", "none"],
        default="asc",
        help="Sort designs by cheat_prob.",
    )
    p.add_argument(
        "--no-trim-suffix",
        action="store_true",
        help="Do not strip trailing '_design' from design_name.",
    )
    p.add_argument(
        "--zero-offset-decades",
        type=float,
        default=1.0,
        help="Place zeros at min_positive / 10**N on log scale.",
    )
    return p.parse_args()


def main() -> int:
    args = parse_args()

    csv_path = Path(args.csv)
    out_path = Path(args.out)
    trim_suffix = not args.no_trim_suffix
    sort = None if args.sort == "none" else args.sort
    zero_offset_decades = float(args.zero_offset_decades)

    if not csv_path.exists():
        raise FileNotFoundError(f"CSV not found: {csv_path}")

    # Load & clean
    df = pd.read_csv(csv_path)
    df.columns = df.columns.str.strip()
    required = {"design_name", "cheat_prob"}
    if not required.issubset(df.columns):
        missing = sorted(required - set(df.columns))
        print(f"[cheat.py] Skip: missing columns {missing} in {csv_path}")
        return 0
    df = df[["design_name", "cheat_prob"]]
    df["cheat_prob"] = pd.to_numeric(df["cheat_prob"], errors="coerce")
    df = df.dropna(subset=["design_name", "cheat_prob"]).astype({"cheat_prob": float})
    if trim_suffix:
        df["design_name"] = df["design_name"].astype(str).str.replace(r"_design$", "", regex=True)
    if sort in ("asc", "desc"):
        df = df.sort_values("cheat_prob", ascending=(sort == "asc"))

    # X-axis & split
    names = df["design_name"].astype(str).tolist()
    x = np.arange(len(df))
    pos_mask = df["cheat_prob"] > 0.0

    # Sizing
    fig_w = max(10, 0.4 * len(names) + 2)
    fig, ax = plt.subplots(figsize=(fig_w, 6))

    if pos_mask.any():
        # plot positives
        x_pos = x[pos_mask.to_numpy()]
        y_pos = df.loc[pos_mask, "cheat_prob"].to_numpy()
        ax.plot(x_pos, y_pos, "o", label=r"$p_{\mathrm{cheat}} > 0$")

        # plot zeros one decade below min positive
        y0 = float(y_pos.min()) / (10.0 ** zero_offset_decades)
        if (~pos_mask).any():
            x_zero = x[(~pos_mask).to_numpy()]
            ax.plot(x_zero, np.full_like(x_zero, y0, dtype=float), "v", label=r"$p_{\mathrm{cheat}} = 0$")
            for xi in x_zero:
                ax.annotate("0", (xi, y0), xytext=(0, 6), textcoords="offset points",
                            ha="center", va="bottom", rotation=90)

        ax.set_yscale("log")
        ax.set_ylim(y0, max(y_pos.max(), y0 * 5))
        ax.set_ylabel(r"$p_{\mathrm{cheat}}$", fontsize=16)
        ax.legend(loc="best", fontsize=14)
    else:
        # all zeros: plot at y=0 on linear axis
        ax.plot(x, np.zeros_like(x, dtype=float), "v")
        for xi in x:
            ax.annotate("0", (xi, 0.0), xytext=(0, 8), textcoords="offset points",
                        ha="center", va="bottom", rotation=90)
        ax.set_ylabel("cheat_prob")

    # ticks, grid, save
    ax.set_xticks(x)
    ax.set_xticklabels(names, rotation=45, ha="right", fontsize=12)
    ax.tick_params(axis="y", labelsize=12)
    ax.grid(True, axis="y", which="both", linestyle="--", alpha=0.45)

    fig.tight_layout()
    out_path.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"Wrote {out_path}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())