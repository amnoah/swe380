"""
fetch_skill_history.py - Issue #9

The GitSkills database only stores the *current* version of each SKILL.md.
To see how a skill changed over time we need an older version too, and the
only place that lives is the repository's Git history.

For a random sample of skills that have 2+ commits, this script:
  1. makes a lightweight clone of the repository (no file contents yet),
  2. asks Git for every commit that touched the skill file (following renames),
  3. finds the commit whose file matches the database exactly. The database's
     file_sha IS Git's blob hash, so this is an exact check, not a guess,
  4. saves the FIRST version and that SNAPSHOT version of the file,
  5. notes whether the file still exists today (some were deleted after
     GitSkills collected them),
  6. writes one row per skill to pairs.tsv, including the ones that failed,
     so the failure rate can be reported honestly.

Usage (from the repository root):
    python tools/fetch_skill_history.py --db agent_skills_sample.db --out history --sample 200

Afterwards, run change_export to compare each old/new pair.
"""

import argparse
import csv
import random
import sqlite3
import subprocess
import tempfile
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

GIT_TIMEOUT_SECONDS = 120
_repo_locks = {}
_lock_guard = threading.Lock()


def repo_lock(repo):
    with _lock_guard:
        return _repo_locks.setdefault(repo.casefold(), threading.Lock())


def pick_skills(db_path, sample_size, seed):
    """Unique skills (one row per distinct content) that have 2+ recorded commits."""
    connection = sqlite3.connect(f"file:{db_path}?mode=ro", uri=True)
    rows = connection.execute(
        """SELECT repo_full_name, path, file_sha, commit_count
           FROM artifacts
           WHERE dedup_primary = 1
             AND history_fetched = 1
             AND commit_count >= 2
             AND content IS NOT NULL
           ORDER BY repo_full_name, path"""
    ).fetchall()
    connection.close()

    print(f"Skills with 2+ commits in the database: {len(rows)}")
    if sample_size and sample_size < len(rows):
        random.seed(seed)
        rows = random.sample(rows, sample_size)
    return rows


def run_git(args, cwd=None):
    """Run a git command and return its output, or None if it failed or timed out."""
    try:
        result = subprocess.run(
            ["git", *args], cwd=cwd, capture_output=True,
            timeout=GIT_TIMEOUT_SECONDS,
        )
    except subprocess.TimeoutExpired:
        return None
    if result.returncode != 0:
        return None
    return result.stdout


def clone(repo, clone_dir):
    """Blobless clone: downloads commit history but only fetches file contents on demand."""
    if (clone_dir / ".git").exists():
        return True
    if clone_dir.exists():
        return False  # Do not overwrite an unrelated or incomplete existing directory.
    url = f"https://github.com/{repo}"
    # Do not leave a half-written cache directory after a failed clone.
    with tempfile.TemporaryDirectory(prefix="clone-", dir=clone_dir.parent) as temp:
        target = Path(temp) / "repo"
        if run_git(["clone", "--quiet", "--filter=blob:none", "--no-checkout", url, str(target)]) is None:
            return False
        if not (target / ".git").exists():
            return False
        target.rename(clone_dir)
    return True


def file_history(clone_dir, path):
    """
    Every commit that touched the file, newest first.
    Returns a list of (commit_hash, commit_date, change_letter, path_after_commit).
    change_letter is A (added), M (modified), R (renamed) or D (deleted).
    The path can differ in older commits if the file was renamed.
    """
    output = run_git(
        ["-c", "core.quotePath=false", "log", "--follow", "--format=COMMIT %H %aI",
         "--name-status", "--", path],
        cwd=clone_dir,
    )
    if output is None:
        return []

    history = []
    commit, date = None, None
    for line in output.decode("utf-8", errors="replace").splitlines():
        if line.startswith("COMMIT "):
            _, commit, date = line.split(" ", 2)
        elif line.strip() and commit:
            fields = line.split("\t")
            # "M\tpath", "A\tpath", "D\tpath" or "R090\told_path\tnew_path"
            history.append((commit, date, fields[0][0], fields[-1]))
            commit = None
    return history


def blob_hash(clone_dir, commit, path):
    """Git's hash of the file at that commit (no download needed)."""
    output = run_git(["rev-parse", f"{commit}:{path}"], cwd=clone_dir)
    return output.decode().strip() if output else None


def save_version(clone_dir, commit, path, destination):
    content = run_git(["show", f"{commit}:{path}"], cwd=clone_dir)
    if content is None:
        return False
    destination.write_bytes(content)
    return True


def fetch_one(skill_id, repo, path, file_sha, clones_dir, versions_dir):
    # Serialize work on the same repository, including lazy blob downloads.
    with repo_lock(repo):
        return fetch_one_locked(skill_id, repo, path, file_sha, clones_dir, versions_dir)


def fetch_one_locked(skill_id, repo, path, file_sha, clones_dir, versions_dir):
    row = {"id": skill_id, "repo": repo, "path": path, "file_sha": file_sha, "status": "ok",
           "old_commit": "", "old_date": "", "old_path": "",
           "new_commit": "", "new_date": "", "commits_before_snapshot": 0,
           "still_exists_today": ""}

    clone_dir = clones_dir / repo.casefold().replace("/", "__")
    if not clone(repo, clone_dir):
        row["status"] = "clone_failed"   # deleted, private, or too slow to clone
        return row

    history = file_history(clone_dir, path)
    if not history:
        row["status"] = "no_history"
        return row
    row["still_exists_today"] = int(history[0][2] != "D")

    # Find the version GitSkills collected: the newest commit whose file hash
    # equals the database's file_sha. Commits after it happened after collection.
    snapshot_index = None
    for index, (commit, _date, change, file_path) in enumerate(history):
        if change != "D" and blob_hash(clone_dir, commit, file_path) == file_sha:
            snapshot_index = index
            break
    if snapshot_index is None:
        row["status"] = "snapshot_version_not_found"
        return row

    history_until_snapshot = history[snapshot_index:]
    row["commits_before_snapshot"] = len(history_until_snapshot)
    if len(history_until_snapshot) < 2:
        row["status"] = "fewer_than_2_commits"
        return row

    snapshot, oldest = history_until_snapshot[0], history_until_snapshot[-1]
    row.update(new_commit=snapshot[0], new_date=snapshot[1],
               old_commit=oldest[0], old_date=oldest[1], old_path=oldest[3])

    saved_old = save_version(clone_dir, oldest[0], oldest[3], versions_dir / f"{skill_id}_old.md")
    saved_new = save_version(clone_dir, snapshot[0], snapshot[3], versions_dir / f"{skill_id}_new.md")
    if not (saved_old and saved_new):
        row["status"] = "file_read_failed"
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--db", required=True, help="path to agent_skills_sample.db")
    parser.add_argument("--out", default="history", help="output folder")
    parser.add_argument("--sample", type=int, default=200, help="how many skills to fetch (0 = all)")
    parser.add_argument("--seed", type=int, default=380, help="random seed, so the sample is reproducible")
    parser.add_argument("--workers", type=int, default=6, help="clones to run at the same time")
    args = parser.parse_args()
    if args.workers < 1 or args.sample < 0:
        parser.error("workers must be positive and sample must be nonnegative")

    out = Path(args.out)
    clones_dir, versions_dir = out / "clones", out / "versions"
    clones_dir.mkdir(parents=True, exist_ok=True)
    versions_dir.mkdir(parents=True, exist_ok=True)

    skills = pick_skills(args.db, args.sample, args.seed)
    print(f"Fetching history for {len(skills)} skills...")

    jobs = []
    with ThreadPoolExecutor(max_workers=args.workers) as pool:
        for number, (repo, path, file_sha, _commits) in enumerate(skills, start=1):
            jobs.append(pool.submit(fetch_one, number, repo, path, file_sha, clones_dir, versions_dir))
        rows = [job.result() for job in jobs]

    columns = ["id", "repo", "path", "file_sha", "status", "old_commit", "old_date", "old_path",
               "new_commit", "new_date", "commits_before_snapshot", "still_exists_today"]
    with open(out / "pairs.tsv", "w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=columns, delimiter="\t", lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)

    ok = sum(row["status"] == "ok" for row in rows)
    print(f"Done: {ok} of {len(rows)} skills have an old and a new version.")
    deleted = sum(row["still_exists_today"] == 0 for row in rows)
    print(f"  (tracked file histories indicating deletion: {deleted})")
    for status in sorted({row["status"] for row in rows} - {"ok"}):
        print(f"  {status}: {sum(row['status'] == status for row in rows)}")
    print(f"Wrote {out / 'pairs.tsv'}")


if __name__ == "__main__":
    main()
