"""
make_figures.py - Issue #10: graph the outputs.

Turns the pipeline's CSV outputs into the figures for the report. Every figure
also saves the numbers behind it as a CSV, so anyone can check or redraw it.

    python tools/make_figures.py --features skill_quality_features.csv \
                                 --changes results/issue9/change_results.csv \
                                 --out figures

Figures:
  1_rq2_odds_ratios.png      RQ2 in one picture: which skill properties go with reuse
  2_reuse_by_feature.png     reuse rate across groups of each property
  3_issue9_change_map.png    how much of each skill was kept vs how much it grew
  4_issue9_change_types.png  how many skills were expanded, edited, rewritten...
"""

import argparse
from pathlib import Path

import matplotlib
matplotlib.use("Agg")  # draw to files, no window needed
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
import statsmodels.api as sm

# Colours: one blue for data, one orange for the highlighted group, greys for everything else.
BLUE, ORANGE = "#2a78d6", "#eb6834"
INK, MUTED, GRID, PAPER = "#1d1d1b", "#6b6a66", "#e4e3df", "#ffffff"
SNAPSHOT = pd.Timestamp("2026-07-31", tz="UTC")


def tidy(ax, title, subtitle=None):
    """Common styling: title on the left, light grid, no box."""
    ax.set_title(title, loc="left", fontsize=12.5, color=INK, fontweight="bold", pad=(34 if "\n" in subtitle else 22) if subtitle else 10)
    if subtitle:
        ax.text(0, 1.02, subtitle, transform=ax.transAxes, fontsize=9, color=MUTED)
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(MUTED)
    ax.tick_params(colors=MUTED, labelsize=9)
    ax.grid(axis="y", color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)


def prepare_features(path):
    data = pd.read_csv(path)
    data["reused"] = (data["repository_count"] >= 2).astype(int)
    data["reused_by_other_owners"] = (data["distinct_owner_count"] >= 2).astype(int)
    created = pd.to_datetime(data["repo_created_at"], utc=True, errors="coerce")
    data["repo_age_years"] = (SNAPSHOT - created).dt.days / 365.25
    data["log_stars"] = np.log1p(data["repo_stars"].fillna(0))
    data["log_prose_words"] = np.log1p(data["prose_word_count"])
    data["log_code_words"] = np.log1p(data["code_word_count"])
    # Flesch scores can fall outside 0-100. Preserve all finite values for
    # sensitivity analysis; the primary model uses a 0-100 detector-quality filter.
    flesch = pd.to_numeric(data["flesch_reading_ease"], errors="coerce")
    data["flesch_valid"] = flesch.where(np.isfinite(flesch))
    return data


# ---------------------------------------------------------------------------
# Figure 1: one logistic regression with every property, shown as odds ratios
# ---------------------------------------------------------------------------

PROPERTIES = [  # (column, label in the figure, is it yes/no?)
    ("has_examples", "Has examples (yes vs no)", True),
    ("log_prose_words", "Prose length (+1 SD)", False),
    ("log_code_words", "Code length (+1 SD)", False),
    ("completeness_score", "Structural completeness (+1 SD)", False),
    ("flesch_valid", "Readability, Flesch (+1 SD)", False),
]
CONTROLS = ["log_stars", "repo_age_years", "has_scripts", "has_references"]


def odds_ratios(data, outcome):
    """Fit reuse ~ properties + controls. Continuous properties are standardised
    (1 SD) so their odds ratios can be compared with each other."""
    columns = [name for name, _, _ in PROPERTIES]
    rows = data.dropna(subset=columns + CONTROLS + [outcome]).copy()
    for name, _, is_yes_no in PROPERTIES:
        if not is_yes_no:
            rows[name] = (rows[name] - rows[name].mean()) / rows[name].std()

    model = sm.Logit(rows[outcome], sm.add_constant(rows[columns + CONTROLS])).fit(disp=0)
    interval = model.conf_int()
    table = pd.DataFrame({
        "property": [label for _, label, _ in PROPERTIES],
        "odds_ratio": np.exp(model.params[columns]).values,
        "ci_low": np.exp(interval.loc[columns, 0]).values,
        "ci_high": np.exp(interval.loc[columns, 1]).values,
        "p_value": model.pvalues[columns].values,
    })
    table["outcome"], table["n"] = outcome, len(rows)
    return table


def figure_odds_ratios(data, out):
    restricted = data[data["flesch_valid"].between(0, 100)]
    tables = pd.concat([odds_ratios(restricted, outcome)
                        for outcome in ("reused", "reused_by_other_owners")])
    tables.to_csv(out / "1_rq2_odds_ratios.csv", index=False)
    sensitivity = pd.concat([odds_ratios(data, outcome)
                             for outcome in ("reused", "reused_by_other_owners")])
    pd.concat([tables.assign(readability_scope="0_to_100_only"),
               sensitivity.assign(readability_scope="all_finite")]).to_csv(
                   out / "1_rq2_readability_sensitivity.csv", index=False)

    fig, ax = plt.subplots(figsize=(9.6, 5.1), facecolor=PAPER)
    positions = np.arange(len(PROPERTIES))[::-1]
    for offset, (outcome, colour, name) in zip(
            (0.13, -0.13),
            (("reused", BLUE, "Copied into 2+ repositories"),
             ("reused_by_other_owners", ORANGE, "Copied by 2+ different owners"))):
        part = tables[tables["outcome"] == outcome]
        ax.hlines(positions + offset, part["ci_low"], part["ci_high"], color=colour, linewidth=2)
        ax.plot(part["odds_ratio"], positions + offset, "o", color=colour, markersize=7, label=name)

    ax.axvline(1, color=MUTED, linewidth=1, linestyle=(0, (4, 3)))
    ax.set_ylim(-0.5, len(PROPERTIES) - 0.15)
    ax.text(1.005, len(PROPERTIES) - 0.45, "OR = 1", color=MUTED, fontsize=8.5)
    ax.set_yticks(positions, [label for _, label, _ in PROPERTIES], fontsize=9.5, color=INK)
    ax.set_xlabel("Odds ratio (right of 1 = more often reused)", color=MUTED, fontsize=9.5)
    ax.legend(frameon=False, fontsize=9, loc="lower right", labelcolor=MUTED)
    n = int(tables["n"].iloc[0])
    tidy(ax, "Which skill properties go with reuse?",
         f"{n:,} unique skills; Flesch 0–100. Bars = 95% CI.\n"
         "Adjusted for stars, repo age, scripts and references.")
    ax.grid(axis="x", color=GRID, linewidth=0.8)
    ax.grid(axis="y", visible=False)
    fig.tight_layout()
    fig.savefig(out / "1_rq2_odds_ratios.png", dpi=200, bbox_inches="tight", pad_inches=0.15)
    plt.close(fig)


# ---------------------------------------------------------------------------
# Figure 2: reuse rate per group, one small panel per property
# ---------------------------------------------------------------------------

def feature_groups(values, column):
    """Use quantile bins without splitting ties; zero code is its own group."""
    if values.empty:
        return pd.Series(index=values.index, dtype="object")
    groups = pd.Series(index=values.index, dtype="object")
    remaining = values
    if column == "code_word_count":
        groups.loc[values == 0] = "0"
        remaining = values[values > 0]
    if not remaining.empty:
        if remaining.nunique() == 1:
            groups.loc[remaining.index] = "All" if column != "code_word_count" else "Positive"
        else:
            bins = pd.qcut(remaining, 3 if column == "code_word_count" else 4, duplicates="drop")
            if len(bins.cat.categories) == 0:
                groups.loc[remaining.index] = "All"
            else:
                for i, interval in enumerate(bins.cat.categories, 1):
                    groups.loc[bins.index[bins == interval]] = f"Q{i}"
    order = [x for x in ["0", "All", "Positive", "Q1", "Q2", "Q3", "Q4"] if x in set(groups.dropna())]
    return pd.Series(pd.Categorical(groups, categories=order, ordered=True), index=values.index)


def figure_reuse_by_feature(data, out):
    panels = [("has_examples", "Examples", None)] + [
        (column, title, 4) for column, title in (
            ("prose_word_count", "Prose length"), ("code_word_count", "Code length"),
            ("completeness_score", "Completeness"), ("flesch_valid", "Readability"))]
    base_rate = data["reused"].mean()
    rows = []

    fig, axes = plt.subplots(1, len(panels), figsize=(12, 3.6), sharey=True, facecolor=PAPER)
    for ax, (column, title, quartiles) in zip(axes, panels):
        values = data[[column, "reused"]].dropna()
        if column == "flesch_valid":
            values = values[values[column].between(0, 100)]
        if quartiles:
            values["group"] = feature_groups(values[column], column)
        else:
            values["group"] = values[column].map({0: "No", 1: "Yes"})
        rates = values.groupby("group", observed=True)["reused"].agg(["mean", "size"])

        colours = [ORANGE if (not quartiles and group == "Yes") else BLUE for group in rates.index]
        ax.bar(range(len(rates)), rates["mean"], color=colours, width=0.62)
        for i, (rate, count) in enumerate(zip(rates["mean"], rates["size"])):
            ax.text(i, rate + 0.006, f"{rate:.0%}", ha="center", fontsize=8.5, color=INK,
                    bbox=dict(facecolor=PAPER, edgecolor="none", pad=1))
        ax.axhline(base_rate, color=MUTED, linewidth=1, linestyle=(0, (4, 3)))
        ax.set_xticks(range(len(rates)), rates.index, fontsize=8.5)
        ax.yaxis.set_major_formatter(lambda v, _: f"{v:.0%}")
        tidy(ax, title)
        for group, (rate, count) in rates.iterrows():
            rows.append({"property": title, "group": str(group).replace("\n", " "), "reuse_rate": rate, "skills": int(count), "min_value": values.loc[values["group"] == group, column].min(), "max_value": values.loc[values["group"] == group, column].max()})

    axes[0].set_ylabel("Share copied into 2+ repositories", color=MUTED, fontsize=9)
    fig.suptitle(f"Reuse rate by skill property (dashed line = all skills, {base_rate:.0%}; readability = Flesch 0–100, higher is easier)",
                 x=0.01, ha="left",
                 fontsize=12.5, fontweight="bold", color=INK)
    fig.tight_layout()
    fig.savefig(out / "2_reuse_by_feature.png", dpi=200)
    plt.close(fig)
    pd.DataFrame(rows).to_csv(out / "2_reuse_by_feature.csv", index=False)


# ---------------------------------------------------------------------------
# Figures 3 and 4: Issue #9 change results
# ---------------------------------------------------------------------------

def figure_change_map(changes, out, source_note=""):
    fig, ax = plt.subplots(figsize=(8, 4.8), facecolor=PAPER)
    is_expanded = changes["change_type"] == "expanded"
    ax.scatter(changes.loc[~is_expanded, "growth"], changes.loc[~is_expanded, "retention"],
               s=22, color=BLUE, alpha=0.55, linewidths=0)
    ax.scatter(changes.loc[is_expanded, "growth"], changes.loc[is_expanded, "retention"],
               s=26, color=ORANGE, alpha=0.85, linewidths=0)

    # The rule lines (from ChangeRules in change_evaluator.h)
    ax.axhline(0.8, color=MUTED, linewidth=1, linestyle=(0, (4, 3)))
    ax.axhline(0.5, color=MUTED, linewidth=1, linestyle=(0, (4, 3)))
    ax.axvline(0.10, color=MUTED, linewidth=1, linestyle=(0, (4, 3)))
    ax.axvline(-0.10, color=MUTED, linewidth=1, linestyle=(0, (4, 3)))
    counts = changes["change_type"].value_counts()
    ax.text(3, 0.84, f"EXPANDED ({counts.get('expanded', 0)})", color=ORANGE, fontsize=9, fontweight="bold")
    ax.text(3, 0.62, f"EDITED ({counts.get('edited', 0)})", color=MUTED, fontsize=9, fontweight="bold")
    ax.text(3, 0.22, f"REWRITTEN ({counts.get('rewritten', 0)})", color=MUTED, fontsize=9, fontweight="bold")

    ax.set_xscale("symlog", linthresh=0.5)
    ax.set_xlim(-1.05, max(50, changes["growth"].max() * 1.2))
    ax.set_ylim(-0.03, 1.05)
    ax.xaxis.set_major_formatter(lambda v, _: f"{v:+.0%}" if v else "0%")
    ax.yaxis.set_major_formatter(lambda v, _: f"{v:.0%}")
    ax.set_xlabel("Growth in lines from first version to collected version", color=MUTED, fontsize=9.5)
    ax.set_ylabel("Lexical retention", color=MUTED, fontsize=9.5)
    tidy(ax, "How skills changed between their first commit and collection",
         f"{len(changes)} skills with 2+ commits; dashed lines are the labelling rules. "
         f"{source_note}" )
    fig.tight_layout()
    fig.savefig(out / "3_issue9_change_map.png", dpi=200)
    plt.close(fig)
    changes[["id", "repo", "path", "change_type", "retention", "growth"]].to_csv(out / "3_issue9_change_map.csv", index=False)


def figure_change_types(changes, out, source_note=""):
    order = ["expanded", "edited", "rewritten", "unchanged", "reduced", "new_skill", "emptied"]
    order = [label for label in order if label in set(changes["change_type"])]
    if not order:
        raise ValueError("No change classifications to plot")
    counts = changes["change_type"].value_counts().reindex(order).fillna(0).astype(int)

    fig, ax = plt.subplots(figsize=(8, 3.6), facecolor=PAPER)
    colours = [ORANGE if label == "expanded" else BLUE for label in order]
    ax.bar(order, counts.values, color=colours, width=0.6)
    for i, count in enumerate(counts.values):
        ax.text(i, count + 1, f"{count} ({count / len(changes):.0%})", ha="center", fontsize=9, color=INK)
    ax.set_ylabel("Skills", color=MUTED, fontsize=9.5)
    ax.set_ylim(0, max(2, counts.max() * 1.22))
    tidy(ax, f"{counts.get('expanded', 0) / len(changes):.0%} of compared skills were expanded",
         "First version vs collected version. " + source_note)
    fig.tight_layout()
    fig.savefig(out / "4_issue9_change_types.png", dpi=200)
    plt.close(fig)
    counts.rename("skills").to_csv(out / "4_issue9_change_types.csv")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--features", default="skill_quality_features.csv")
    parser.add_argument("--changes", default="results/issue9/change_results.csv")
    parser.add_argument("--out", default="figures")
    parser.add_argument("--historical-results", action="store_true", help="Mark pre-fix Issue #9 comparisons as historical")
    args = parser.parse_args()

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)

    features = prepare_features(args.features)
    figure_odds_ratios(features, out)
    figure_reuse_by_feature(features, out)
    print("Wrote RQ2 figures 1-2")

    if Path(args.changes).exists():
        changes = pd.read_csv(args.changes)
        note = "Pre-fix evaluator results; rerun required." if args.historical_results or Path(args.changes).with_name("PRE_FIX_RESULTS.md").is_file() else ""
        if changes.empty:
            print("Skipped Issue #9 figures: no comparisons")
            return
        figure_change_map(changes, out, note)
        figure_change_types(changes, out, note)
        print("Wrote Issue #9 figures 3-4")
    else:
        print(f"Skipped Issue #9 figures: {args.changes} not found")
    print(f"Figures and their data are in {out}/")


if __name__ == "__main__":
    main()
