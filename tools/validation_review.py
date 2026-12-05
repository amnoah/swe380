"""Prepare independent structural-change review sheets and combine completed reviews."""
import argparse
from pathlib import Path

import pandas as pd

from analyze_changes import LABELS, score

REVIEW_COLUMNS = ["id", "repo", "old_version_url", "new_version_url", "compare_url"]


def prepare(master_path, out):
    master = pd.read_csv(master_path, dtype="string")
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    for reviewer in ("A", "B"):
        path = out / f"reviewer_{reviewer}.csv"
        if path.exists():
            raise FileExistsError(f"Refusing to overwrite {path}")
    for reviewer in ("A", "B"):
        sheet = master[REVIEW_COLUMNS].copy()
        sheet["label"] = ""
        sheet["notes"] = ""
        sheet.to_csv(out / f"reviewer_{reviewer}.csv", index=False)
    print(f"Created two blinded review sheets in {out}. Allowed labels: {', '.join(LABELS)}")


def combine(master_path, reviewer_a, reviewer_b, output):
    master = pd.read_csv(master_path, dtype="string")
    if master["id"].isna().any() or master["id"].duplicated().any():
        raise ValueError("Master must contain unique nonblank IDs")
    for name, path in (("A", reviewer_a), ("B", reviewer_b)):
        review = pd.read_csv(path, dtype="string")
        if review["id"].duplicated().any() or set(review["id"]) != set(master["id"]):
            raise ValueError(f"Reviewer {name} IDs do not match the master sheet")
        ordered = review.set_index("id").loc[master["id"]].reset_index()
        if not ordered[REVIEW_COLUMNS].equals(master[REVIEW_COLUMNS].reset_index(drop=True)):
            raise ValueError(f"Reviewer {name} source links do not match the master sheet")
        labels = ordered["label"].str.strip().str.lower().replace("", pd.NA)
        invalid = labels.notna() & ~labels.isin(LABELS)
        if invalid.any():
            raise ValueError(f"Reviewer {name} has invalid labels: {labels[invalid].unique().tolist()}")
        master[f"annotator_{name}"] = labels
        master[f"notes_{name}"] = ordered["notes"]
    output = Path(output)
    if output.exists():
        raise FileExistsError(f"Refusing to overwrite {output}")
    output.parent.mkdir(parents=True, exist_ok=True)
    master.to_csv(output, index=False)
    score(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    prep = sub.add_parser("prepare")
    prep.add_argument("master")
    prep.add_argument("--out", required=True)
    merge = sub.add_parser("combine")
    merge.add_argument("master")
    merge.add_argument("reviewer_a")
    merge.add_argument("reviewer_b")
    merge.add_argument("--out", required=True)
    args = parser.parse_args()
    if args.command == "prepare":
        prepare(args.master, args.out)
    else:
        combine(args.master, args.reviewer_a, args.reviewer_b, args.out)


if __name__ == "__main__":
    main()
