# Issue #9: Determining whether a skill was expanded (and improved)

**Issue text:** "Find a way to determine if a skill is expanded upon for later uses."

## The idea in one paragraph

The GitSkills database only stores the version of each skill at the time it was collected. To see whether a
skill grew, we also need an *earlier* version, and the only place that exists is the repository's Git
history. So we take a sample of skills that have two or more commits, download their first version from
GitHub, and compare it line by line with the collected version. Each pair gets a label (expanded, edited,
rewritten, reduced, unchanged, new_skill or emptied). We also re-measure the RQ2 quality indicators (length, examples,
completeness, readability) on both versions, so we can say *what* was added, not just *how much*.

## How to run it

```bash
# 1. Download first + collected versions for 200 eligible skills (needs internet)
python tools/fetch_skill_history.py --db agent_skills_sample.db --out history_corrected --sample 200 --seed 380 --workers 6

# 2. Compare every pair (C++)
mkdir -p results/issue9_corrected
./build/change_export history_corrected/pairs.tsv history_corrected/versions results/issue9_corrected/change_results.csv

# 3. Summary table + the hand-labelling sheet
cp history_corrected/pairs.tsv results/issue9_corrected/pairs.tsv
python tools/analyze_changes.py results/issue9_corrected/change_results.csv --out results/issue9_corrected

# 4. Regenerate all four figures using the corrected results
python tools/make_figures.py --features skill_quality_features.csv --changes results/issue9_corrected/change_results.csv --out figures
```

`history_corrected/` holds the Git clones and raw version files. It is in `.gitignore`; never commit it.
Install Python dependencies with `python -m pip install -r requirements-issues.txt`. The commands above assume a Unix-style shell and a Release build in `build/`. On Windows, use the corresponding PowerShell commands and the actual build directory (the local run used `build-issues/change_export.exe`).

## How a pair is compared (`evaluations/change/change_evaluator.cpp`)

Both versions are cut into non-blank lines; YAML front matter is skipped. Ordinary prose is normalized
for whitespace and letter case. Fenced code (backticks or tildes), indented lines and lines containing inline backticks
preserve case and indentation for exact matching. Only fenced lines are excluded from fuzzy
matching: reworded sentences containing inline code and indented prose can still count as edits. This is a Markdown heuristic, not a language parser. Then each old line is matched:

| Count | Meaning |
|---|---|
| kept | the exact line is still there |
| edited | not exact, but has a word-set Dice similarity of at least 0.60 with a new line (e.g. a typo fix) |
| removed | no match at all |
| added | new lines that do not match any old line |
| moved | kept lines that changed position (step order changed) |

Two numbers come out of that:

- **retention** = (kept + edited) / old lines, i.e. lexical retention, not preservation of meaning
- **growth** = (new lines − old lines) / old lines, i.e. how much longer it got

## Labels (fixed before looking at results)

| Label | Rule |
|---|---|
| unchanged | nothing changed (same normalized lines, same order), or both have no analyzed lines |
| new_skill | no analyzed old lines, but new lines exist |
| emptied | analyzed old lines exist, but no new lines |
| expanded | retention ≥ 80% **and** growth ≥ +10% |
| reduced | retention ≥ 80% **and** growth ≤ −10% |
| rewritten | retention < 50% |
| edited | everything else (small edits, reordering, moderate changes) |

The thresholds live in `ChangeRules` in `change_evaluator.h`. Change them only as a team, and before
re-running, never after looking at results.

### Why not the first prototype's rules?

The prototype labelled a pair "expanded" only if **no** line was removed. On 176 real skills it called
only 18 expanded and put 111 in "reworked", including skills that doubled in size while keeping 95% of
their text, because one typo fix counts as a removed line. Counting reworded lines as *edited* and
labelling by retention and growth fixes that: 41 of the prototype's "reworked" skills were labelled "expanded" in the earlier analysis. These prototype comparisons refer to the 176-pair baseline, not the new run.

## How we know the fetched versions are right

The database's `file_sha` is Git's own hash of the file. The fetcher only accepts the commit whose file
hash equals `file_sha`, so every "collected version" is exactly the file GitSkills saw. Skills where no
commit matched are reported (`snapshot_version_not_found`), not guessed.

## Historical results (sample of 200, seed 380; pre-fix evaluator)

These counts are preserved from the supplied dataset, not recomputed with the corrected evaluator.
Use the saved original version files to recompute the same pairs with the current evaluator.
A new retrieval may change coverage and should be identified separately.

See `results/issue9/change_summary.md` for the full tables.

- 176 of 200 skills had both versions. 18 repositories could not be cloned (deleted, private or too
  slow), 3 had fewer than 2 usable commits, 2 had no history, 1 had no matching version.
- **Labels:** expanded 52 (30%), edited 73 (41%), rewritten 25 (14%), unchanged 25 (14%), reduced 1.
  "Unchanged" skills had commits that only touched the front matter or whitespace.
- **Expansion rarely adds examples:** only 1 of 52 expanded skills went from no examples to having
  examples. Completeness went up in 11 of 52 and down in 11 of 52 (change greater than 0.01).
- **Which skills get expanded?** About 30% overall. Skills that started with examples were expanded
  39% of the time vs 28% without, but the intervals overlap a lot (n = 18 vs 158), so the sample
  cannot tell them apart. Starting length made no difference (30% vs 30%).
- **Bonus finding for survival:** 26 of 180 tracked file histories (14%) indicated deletion.
  This does not establish permanent removal; the skill may have moved or been renamed.

## Corrected historical results (December 3, 2026; sample of 200, seed 380)

The new retrieval returned 168 of 200 pairs (84%). Each collected version was checked against the
stored `file_sha`. The corrected evaluator processed all 168 available pairs; 32 were skipped because
retrieval failed. The earlier 176-pair results remain a separate, pre-fix baseline.

| Fetch result | Skills |
|---|---:|
| ok | 168 |
| clone_failed | 19 |
| no_history | 8 |
| fewer_than_2_commits | 3 |
| file_read_failed | 2 |

| Label | Skills | Share |
|---|---:|---:|
| expanded | 50 | 29.8% |
| edited | 70 | 41.7% |
| rewritten | 24 | 14.3% |
| reduced | 1 | 0.6% |
| unchanged | 23 | 13.7% |
| Total | 168 | 100% |

Median lexical retention was 98%; median line growth was +4%. Four skills started with fewer than
five analyzed lines. Expanded skills had median word growth of +62%. Five skills gained examples;
completeness increased in 32 and decreased in 20. Among expanded skills, only one gained examples;
completeness increased in 11 and decreased in 10.

| Exploratory group | Skills | Expanded | Rate | 95% CI |
|---|---:|---:|---:|---|
| All | 168 | 50 | 30% | 23%–37% |
| First version had examples | 17 | 7 | 41% | 22%–64% |
| First version had no examples | 151 | 43 | 28% | 22%–36% |
| First version shorter than median | 84 | 26 | 31% | 22%–41% |
| First version longer than median | 84 | 24 | 29% | 20%–39% |

The intervals overlap and do not establish a difference or equivalence between groups.
Also, 25 of 173 tracked file histories (14%) indicated deletion, which may reflect moves or renames
rather than permanent removal.

The distribution of labels is similar to the pre-fix baseline, but the retrieval coverage differs.
This comparison cannot isolate the effect of evaluator changes from changes in available pairs.
See `results/issue9_corrected/change_summary.md`, `pairs.tsv` and `change_results.csv` for the full results.

## Expanded is not the same as improved

A longer skill is not automatically a better one. That is why the exporter also records the change in
examples, completeness and readability for every pair. Together these give a *defensible* reading of
"improved": a skill that was expanded **and** gained quality indicators. We report the two separately
and do not merge them into one score.

## Single-reviewer validation (December 3, 2026)

One reviewer supplied change labels and notes for 33 skill pairs from the corrected run. The review
sheet has no tool-label column. The completed labels were compared with the automated evaluator by
skill ID; there was no second human reviewer. The review was revised after feedback, so this is not
an independently replicated or strictly blind estimate of accuracy.

| Measure | Result |
|---|---:|
| Pairs reviewed | 33 |
| Matching classifications | 27 |
| Disagreements | 6 |
| Observed agreement | 81.82% |
| Cohen's kappa (reviewer vs evaluator) | 0.7640 |

Confusion matrix (rows = reviewer, columns = evaluator):

| Reviewer / evaluator | edited | expanded | reduced | rewritten | unchanged |
|---|---:|---:|---:|---:|---:|
| edited | 7 | 0 | 1 | 0 | 3 |
| expanded | 0 | 8 | 0 | 0 | 0 |
| reduced | 1 | 0 | 0 | 1 | 0 |
| rewritten | 0 | 0 | 0 | 7 | 0 |
| unchanged | 0 | 0 | 0 | 0 | 5 |

Agreement was complete for the reviewed expanded, rewritten and unchanged categories. The six
disagreements involved edited or reduced reviewer labels. The reduced category had only two
reviewed cases, and neither `new_skill` nor `emptied` was represented. These results describe this
sample, not accuracy on all skills. Inter-human-reviewer agreement was not measured.
ChatGPT provided review guidance, feedback on an earlier reviewer sheet and scoring code.
The extent of any AI assistance in assigning the final labels has not been established.

To reproduce the calculation using the saved completed review:

```bash
python tools/score_single_review.py --folder results/issue9_corrected
```

This checks the review and master IDs, labels and source metadata, and writes
`validation_single_reviewer.csv`, `validation_confusion_matrix.csv` and `validation_single_reviewer.md`.
The existing `validation_review.py` two-reviewer workflow remains available for future independent
reviews. Do not duplicate a single review to calculate inter-human agreement.

## Limits

- Only skills with 2+ commits can be studied: 982 of 13,000 unique skills (7.6%). They are not a random
  sample of all skills.
- First version vs collected version only; changes in between are not looked at.
- Outside fenced code, formatting-sensitive lines may be counted as edited by lexical similarity; this does not establish semantic equivalence.
- Lexical overlap does not guarantee semantic equivalence. Unmarked code, nested Markdown fences,
  and blank lines inside code are not fully modeled.
- Line-based: re-wrapping a paragraph looks like an edit. A skill that started as a tiny stub (4 of
  168 had under 5 lines in the corrected run) shows huge growth.
- The 0.60 word-set Dice similarity threshold is a judgement call; the single-reviewer agreement is a limited check.
- Only 168 of 200 sampled skills yielded usable version pairs. Retrieval failures may introduce selection bias.
- A single reviewer and a small validation sample cannot establish inter-human reliability or general detector accuracy.
