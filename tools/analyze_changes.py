"""
analyze_changes.py - Issue #9

Summarises results/issue9/change_results.csv (made by change_export) and
prepares the hand-labelling sheet used to check the change labels.

    python tools/analyze_changes.py results/issue9/change_results.csv --out results/issue9

After two team members fill in the sheet, score it with:

    python tools/analyze_changes.py --score results/issue9/validation_sheet.csv

Outputs:
    change_summary.md        the numbers for the report
    validation_sheet.csv     up to 8 skills per label, with links to both versions on GitHub
"""

import argparse
import math
from pathlib import Path

import pandas as pd

LABELS = ["expanded", "edited", "rewritten", "reduced", "unchanged", "new_skill", "emptied"]
SEED = 380


def wilson_interval(successes, total, z=1.96):
    """95% confidence interval for a proportion. Works for small samples, unlike +-2 standard errors."""
    if total == 0:
        return (float("nan"), float("nan"))
    p = successes / total
    centre = (p + z * z / (2 * total)) / (1 + z * z / total)
    margin = z * math.sqrt(p * (1 - p) / total + z * z / (4 * total * total)) / (1 + z * z / total)
    return (centre - margin, centre + margin)


def rate_line(name, mask_group, mask_hit):
    total, hits = int(mask_group.sum()), int((mask_group & mask_hit).sum())
    low, high = wilson_interval(hits, total)
    share = hits / total if total else float("nan")
    return f"| {name} | {total} | {hits} | {share:.0%} | {low:.0%}–{high:.0%} |"


def summarise(changes, pairs, out_folder, historical=False):
    lines = ["# Issue #9: how skills change between their first version and the collected version", ""]

    if historical:
        lines += ["**Historical results from the pre-fix evaluator. Re-run with the corrected evaluator before treating these counts as current.**", ""]

    if pairs is not None:
        status = pairs["status"].value_counts()
        lines += [f"Sampled {len(pairs)} skills with 2+ commits (seed {SEED}). "
                  f"{status.get('ok', 0)} had a first version and the exact collected version "
                  f"(checked against the database's file_sha).", "",
                  "| Fetch result | Skills |", "|---|---:|"]
        lines += [f"| {name} | {count} |" for name, count in status.items()]
        exists = pd.to_numeric(pairs["still_exists_today"], errors="coerce")  # blank when the clone failed
        gone, known = int((exists == 0).sum()), int(exists.notna().sum())
        if known:
            lines += ["", f"**{gone} of {known} tracked file histories ({gone / known:.0%}) indicated deletion.** "
                      "This does not establish that the skill is absent from the repository; it may have moved or been renamed.", ""]

    counts = changes["change_type"].value_counts().reindex(LABELS).dropna().astype(int)
    lines += ["## Change labels", "", "| Label | Skills | Share |", "|---|---:|---:|"]
    lines += [f"| {label} | {n} | {n / len(changes):.0%} |" for label, n in counts.items()]
    tiny = int((changes["old_lines"] < 5).sum())
    lines += ["", f"Median retention {changes['retention'].median():.2f}; median growth {changes['growth'].median():+.0%}. "
                  f"Skills whose first version was a stub of under 5 lines (very large growth): {tiny}.", ""]

    # What do expansions add?
    gained = (changes["old_has_examples"] == 0) & (changes["new_has_examples"] == 1)
    completeness_down = changes["new_completeness"] < changes["old_completeness"] - 0.01
    completeness_up = changes["new_completeness"] > changes["old_completeness"] + 0.01
    lines += ["## What changed, by label", "",
              "| Label | Skills | Gained examples | Completeness went up | Completeness went down | Median word growth |", "|---|---:|---:|---:|---:|---:|"]
    for label in counts.index:
        group = changes["change_type"] == label
        word_growth = (changes.loc[group, "new_words"] / changes.loc[group, "old_words"].clip(lower=1) - 1).median()
        lines.append(f"| {label} | {group.sum()} | {(gained & group).sum()} | {(completeness_up & group).sum()} | {(completeness_down & group).sum()} | {word_growth:+.0%} |")

    # Which skills get expanded? Exploratory, small sample.
    expanded = changes["change_type"] == "expanded"
    had_examples = changes["old_has_examples"] == 1
    short = changes["old_words"] < changes["old_words"].median()
    lines += ["", "## Which skills were expanded? (exploratory, small sample)", "",
              "| Group | Skills | Expanded | Rate | 95% CI |", "|---|---:|---:|---:|---|",
              rate_line("All", changes["change_type"].notna(), expanded),
              rate_line("First version had examples", had_examples, expanded),
              rate_line("First version had no examples", ~had_examples, expanded),
              rate_line("First version shorter than median", short, expanded),
              rate_line("First version longer than median", ~short, expanded),
              "", "These exploratory intervals overlap; they do not establish a difference or equivalence between groups.", ""]

    lines += ["## Limits", "",
              "- Only skills with 2+ commits can be studied (982 of 13,000 unique skills, 7.6%), so this is not a random sample of all skills.",
              "- Labels describe *how much* changed, not whether the new version is better.",
              "- Thresholds were fixed before looking at results: retention >= 0.8 and growth >= 10% = expanded; retention < 0.5 = rewritten.",
              "- Labels are not yet checked against human judgement. See validation_sheet.csv.", ""]

    (out_folder / "change_summary.md").write_text("\n".join(lines), encoding="utf-8")
    print("\n".join(lines))


def validation_sheet(changes, pairs, out_folder):
    """Up to 8 random skills per label, with links so a person can compare the versions."""
    path = out_folder / "validation_sheet.csv"
    if path.exists():
        print(f"Preserved existing {path}; use a new output directory for a fresh sample.")
        return
    if changes.empty:
        print("No comparisons available for manual validation.")
        return
    merged = changes.merge(pairs[["id", "old_commit", "old_path", "new_commit"]], on="id", how="left")
    chunks = []
    for label in merged["change_type"].unique():
        group = merged[merged["change_type"] == label]
        chunks.append(group.sample(min(8, len(group)), random_state=SEED))
    picked = pd.concat(chunks).sample(frac=1, random_state=SEED)  # shuffle so labels are not grouped together

    sheet = pd.DataFrame({
        "id": picked["id"],
        "repo": picked["repo"],
        "old_version_url": "https://github.com/" + picked["repo"] + "/blob/" + picked["old_commit"] + "/" + picked["old_path"],
        "new_version_url": "https://github.com/" + picked["repo"] + "/blob/" + picked["new_commit"] + "/" + picked["path"],
        "compare_url": "https://github.com/" + picked["repo"] + "/compare/" + picked["old_commit"] + "..." + picked["new_commit"],
        "tool_label": picked["change_type"],
        "annotator_A": "",
        "annotator_B": "",
        "notes": "",
    })
    path = out_folder / "validation_sheet.csv"
    sheet.to_csv(path, index=False)
    print(f"\nWrote {path} ({len(sheet)} skills). Label each one as: {', '.join(LABELS)}. "
          "Cover the tool_label column while labelling.")


def cohen_kappa(a, b):
    observed = (a == b).mean()
    expected = sum((a == label).mean() * (b == label).mean() for label in set(a) | set(b))
    return (observed - expected) / (1 - expected) if expected < 1 else float("nan")


def score(sheet_path):
    sheet = pd.read_csv(sheet_path, dtype={
        "annotator_A": "string", "annotator_B": "string", "tool_label": "string"
    })
    for column in ["annotator_A", "annotator_B", "tool_label"]:
        sheet[column] = sheet[column].str.strip().str.lower().replace("", pd.NA)
        invalid = sheet[column].notna() & ~sheet[column].isin(LABELS)
        if invalid.any():
            raise ValueError(f"Invalid {column} labels: {sheet.loc[invalid, column].unique().tolist()}")
    total = len(sheet)
    sheet = sheet.dropna(subset=["annotator_A", "annotator_B"])
    print(f"Labelled skills: {len(sheet)}/{total}")
    if sheet.empty:
        print("No completed paired annotations found. Agreement and accuracy are not available.")
        return
    if sheet["tool_label"].isna().any():
        raise ValueError("Completed rows must contain a tool label.")
    a, b = sheet["annotator_A"], sheet["annotator_B"]
    kappa = cohen_kappa(a, b)
    kappa_text = f"{kappa:.2f}" if math.isfinite(kappa) else "undefined (no label variation)"
    print(f"Annotators agree on {(a == b).mean():.0%} (Cohen's kappa {kappa_text})")
    agreed = sheet[a == b]
    if agreed.empty:
        print("No agreed annotations; tool agreement is not available.")
        return
    truth = agreed["annotator_A"]
    print(f"Tool matches the annotators on {(agreed['tool_label'] == truth).mean():.0%} of the {len(agreed)} skills they agree on")
    print(pd.crosstab(truth.rename("annotators"), agreed["tool_label"].rename("tool")))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("changes", nargs="?", help="results/issue9/change_results.csv")
    parser.add_argument("--pairs", help="pairs.tsv from fetch_skill_history.py (default: next to the changes file)")
    parser.add_argument("--out", default="results/issue9")
    parser.add_argument("--historical-results", action="store_true", help="Mark pre-fix comparisons as historical")
    parser.add_argument("--score", help="score a filled-in validation sheet instead")
    args = parser.parse_args()

    if args.score:
        score(args.score)
        return
    if not args.changes:
        parser.error("give the change_results.csv file, or --score")

    changes = pd.read_csv(args.changes)
    pairs_path = Path(args.pairs) if args.pairs else Path(args.changes).with_name("pairs.tsv")
    pairs = pd.read_csv(pairs_path, sep="\t") if pairs_path.exists() else None
    out_folder = Path(args.out)
    out_folder.mkdir(parents=True, exist_ok=True)

    historical = args.historical_results or Path(args.changes).with_name("PRE_FIX_RESULTS.md").is_file()
    summarise(changes, pairs, out_folder, historical)
    if pairs is not None:
        validation_sheet(changes, pairs, out_folder)


if __name__ == "__main__":
    main()
