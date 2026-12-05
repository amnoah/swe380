"""Score one completed review against the evaluator (Issue #9).

ChatGPT-assisted scoring script, December 3, 2026. Does not edit reviewer labels.
"""
import argparse
from pathlib import Path

import pandas as pd

LABELS = {"expanded", "edited", "rewritten", "reduced", "unchanged", "new_skill", "emptied"}
METADATA = ["id", "repo", "old_version_url", "new_version_url", "compare_url"]


def score(folder):
    folder = Path(folder)
    master = pd.read_csv(folder / "validation_sheet.csv", dtype=str)
    reviewer = pd.read_csv(folder / "reviewers/reviewer_A.csv", dtype=str)
    if not len(master) or len(master) != len(reviewer):
        raise ValueError("Master and reviewer must contain the same nonzero number of rows")
    for name, sheet in [("Master", master), ("Reviewer", reviewer)]:
        if sheet["id"].isna().any() or not sheet["id"].is_unique:
            raise ValueError(f"{name} must have unique, nonblank IDs")
    if set(master["id"]) != set(reviewer["id"]):
        raise ValueError("IDs do not match")
    ordered = reviewer.set_index("id").loc[master["id"]].reset_index()
    if not ordered[METADATA].equals(master[METADATA].reset_index(drop=True)):
        raise ValueError("Reviewer source metadata does not match master")
    if not reviewer["label"].isin(LABELS).all() or not master["tool_label"].isin(LABELS).all():
        raise ValueError("Invalid or missing labels")

    results = master[["id", "tool_label"]].merge(reviewer[["id", "label", "notes"]], on="id", validate="one_to_one")
    results["agreement"] = results["tool_label"] == results["label"]
    total = len(results)
    matches = int(results["agreement"].sum())
    observed = matches / total
    tool = results["tool_label"].value_counts(normalize=True)
    human = results["label"].value_counts(normalize=True)
    expected = sum(tool.get(label, 0) * human.get(label, 0) for label in sorted(LABELS))
    kappa = (observed - expected) / (1 - expected) if expected < 1 else float("nan")
    matrix = pd.crosstab(results["label"], results["tool_label"], rownames=["Reviewer A"], colnames=["Evaluator"])
    report = f"""# Single-reviewer validation

Skills reviewed: {total}
Matching classifications: {matches}
Disagreements: {total - matches}
Agreement: {observed:.2%}
Cohen's kappa: {kappa:.4f}

Only one reviewer participated.
Inter-human-reviewer agreement was not measured.

Confusion matrix:

{matrix.to_string()}
"""
    results.to_csv(folder / "validation_single_reviewer.csv", index=False)
    matrix.to_csv(folder / "validation_confusion_matrix.csv")
    (folder / "validation_single_reviewer.md").write_text(report, encoding="utf-8")
    print(report)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--folder", default="results/issue9_corrected")
    score(parser.parse_args().folder)
