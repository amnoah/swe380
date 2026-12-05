"""Regression tests for the issue 9/10 scripts. No network or database required."""
import contextlib
import io
from pathlib import Path
import sys
import tempfile
import threading
import time
import unittest
from concurrent.futures import ThreadPoolExecutor
from unittest.mock import patch

import pandas as pd

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import analyze_changes as analysis
import fetch_skill_history as history
import make_figures as figures
import validation_review as review


class ValidationTests(unittest.TestCase):
    def score(self, rows):
        with tempfile.TemporaryDirectory() as tmp:
            sheet = Path(tmp) / "sheet.csv"
            pd.DataFrame(rows, columns=["annotator_A", "annotator_B", "tool_label"]).to_csv(sheet, index=False)
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                analysis.score(sheet)
            return output.getvalue()

    def test_empty_annotations(self):
        self.assertIn("No completed paired annotations", self.score([[None, None, "edited"], ["  ", "edited", "edited"]]))

    def test_no_agreement(self):
        self.assertIn("No agreed annotations", self.score([["edited", "expanded", "edited"]]))

    def test_valid_annotations_and_case(self):
        result = self.score([[" EDITED ", "edited", "edited"], ["expanded", "expanded", "expanded"]])
        self.assertIn("100%", result)
        self.assertIn("1.00", result)

    def test_constant_labels(self):
        self.assertIn("undefined", self.score([["edited", "edited", "edited"]]))

    def test_invalid_labels(self):
        with self.assertRaises(ValueError):
            self.score([["better", "edited", "edited"]])

    def test_existing_validation_sheet_preserved(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            sheet = folder / "validation_sheet.csv"
            sheet.write_text("existing annotations", encoding="utf-8")
            analysis.validation_sheet(pd.DataFrame(), None, folder)
            self.assertEqual(sheet.read_text(), "existing annotations")


    def test_blinded_sheets_and_merge(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            master = folder / "master.csv"
            pd.DataFrame({"id": [1, 2], "repo": ["a/b", "c/d"],
                          "old_version_url": ["old1", "old2"], "new_version_url": ["new1", "new2"],
                          "compare_url": ["diff1", "diff2"], "tool_label": ["edited", "expanded"]}).to_csv(master, index=False)
            review.prepare(master, folder / "blind")
            paths = [folder / "blind" / f"reviewer_{name}.csv" for name in "AB"]
            for path in paths:
                sheet = pd.read_csv(path)
                self.assertNotIn("tool_label", sheet.columns)
                sheet["label"] = ["edited", "expanded"]
                sheet.iloc[::-1].to_csv(path, index=False)
            output = folder / "combined.csv"
            review.combine(master, *paths, output)
            self.assertEqual(pd.read_csv(output)["annotator_A"].tolist(), ["edited", "expanded"])
            with self.assertRaises(FileExistsError):
                review.prepare(master, folder / "blind")


class HistoryTests(unittest.TestCase):
    def test_same_repository_serialized(self):
        active = 0
        peak = 0
        guard = threading.Lock()

        def worker(*args):
            nonlocal active, peak
            with guard:
                active += 1
                peak = max(peak, active)
            time.sleep(0.02)
            with guard:
                active -= 1
            return args[0]

        with patch.object(history, "fetch_one_locked", side_effect=worker):
            with ThreadPoolExecutor(max_workers=4) as pool:
                jobs = [pool.submit(history.fetch_one, i, repo, "skill.md", "hash", None, None)
                        for i, repo in enumerate(["Owner/Repo", "owner/repo", "OWNER/REPO", "owner/repo"])]
                self.assertEqual([j.result() for j in jobs], list(range(4)))
        self.assertEqual(peak, 1)

    def test_failed_clone_leaves_no_partial_directory(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            target = folder / "repo"

            def fail(args, cwd=None):
                Path(args[-1]).mkdir()
                return None

            with patch.object(history, "run_git", side_effect=fail):
                self.assertFalse(history.clone("owner/repo", target))
            self.assertFalse(target.exists())
            self.assertEqual(list(folder.iterdir()), [])

    def test_successful_clone_is_cached(self):
        with tempfile.TemporaryDirectory() as tmp:
            target = Path(tmp) / "repo"

            def succeed(args, cwd=None):
                (Path(args[-1]) / ".git").mkdir(parents=True)
                return b""

            with patch.object(history, "run_git", side_effect=succeed) as git:
                self.assertTrue(history.clone("owner/repo", target))
                self.assertTrue(history.clone("owner/repo", target))
                self.assertEqual(git.call_count, 1)


class GraphTests(unittest.TestCase):
    def test_finite_flesch_scores_not_clipped(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "features.csv"
            pd.DataFrame({"repository_count": [1]*4, "distinct_owner_count": [1]*4,
                          "repo_created_at": ["2025-01-01"]*4, "repo_stars": [0]*4,
                          "prose_word_count": [10]*4, "code_word_count": [0]*4,
                          "flesch_reading_ease": [-50, 120, 45, float("inf")]}).to_csv(path, index=False)
            data = figures.prepare_features(path)
            self.assertEqual(data["flesch_valid"].iloc[:3].tolist(), [-50, 120, 45])
            self.assertTrue(pd.isna(data["flesch_valid"].iloc[3]))

    def test_ties_and_zero_code(self):
        values = pd.Series([0, 0, 0, 1, 1, 2, 3, 10])
        groups = figures.feature_groups(values, "code_word_count")
        self.assertEqual(list(groups.iloc[:3]), ["0"]*3)
        self.assertFalse(groups.isna().any())
        self.assertEqual(groups.iloc[3], groups.iloc[4])
        tied = figures.feature_groups(pd.Series([1]*10), "completeness_score")
        self.assertEqual(tied.nunique(), 1)

    def test_change_graph_includes_empty_and_new_labels(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            changes = pd.DataFrame({"change_type": ["expanded", "new_skill", "emptied", "edited"]})
            figures.figure_change_types(changes, folder)
            counts = pd.read_csv(folder / "4_issue9_change_types.csv", index_col=0)
            self.assertEqual(int(counts["skills"].sum()), 4)
            self.assertIn("new_skill", counts.index)
            self.assertIn("emptied", counts.index)
            self.assertTrue((folder / "4_issue9_change_types.png").is_file())


if __name__ == "__main__":
    unittest.main()
