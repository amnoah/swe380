# Issue #9: how skills change between their first version and the collected version

**Historical results from the pre-fix evaluator. Re-run with the corrected evaluator before treating these counts as current.**

Sampled 200 skills with 2+ commits (seed 380). 176 had a first version and the exact collected version (checked against the database's file_sha).

| Fetch result | Skills |
|---|---:|
| ok | 176 |
| clone_failed | 18 |
| fewer_than_2_commits | 3 |
| no_history | 2 |
| snapshot_version_not_found | 1 |

**26 of 180 tracked file histories (14%) indicated deletion.** This does not establish that the skill is absent from the repository; it may have moved or been renamed.

## Change labels

| Label | Skills | Share |
|---|---:|---:|
| expanded | 52 | 30% |
| edited | 73 | 41% |
| rewritten | 25 | 14% |
| reduced | 1 | 1% |
| unchanged | 25 | 14% |

Median retention 1.00; median growth +4%. Skills whose first version was a stub of under 5 lines (very large growth): 4.

## What changed, by label

| Label | Skills | Gained examples | Completeness went up | Completeness went down | Median word growth |
|---|---:|---:|---:|---:|---:|
| expanded | 52 | 1 | 11 | 11 | +61% |
| edited | 73 | 1 | 8 | 2 | +5% |
| rewritten | 25 | 3 | 13 | 8 | +14% |
| reduced | 1 | 0 | 0 | 0 | -6% |
| unchanged | 25 | 0 | 1 | 0 | +0% |

## Which skills were expanded? (exploratory, small sample)

| Group | Skills | Expanded | Rate | 95% CI |
|---|---:|---:|---:|---|
| All | 176 | 52 | 30% | 23%–37% |
| First version had examples | 18 | 7 | 39% | 20%–61% |
| First version had no examples | 158 | 45 | 28% | 22%–36% |
| First version shorter than median | 88 | 26 | 30% | 21%–40% |
| First version longer than median | 88 | 26 | 30% | 21%–40% |

These exploratory intervals overlap; they do not establish a difference or equivalence between groups.

## Limits

- Only skills with 2+ commits can be studied (982 of 13,000 unique skills, 7.6%), so this is not a random sample of all skills.
- Labels describe *how much* changed, not whether the new version is better.
- Thresholds were fixed before looking at results: retention >= 0.8 and growth >= 10% = expanded; retention < 0.5 = rewritten.
- Labels are not yet checked against human judgement. See validation_sheet.csv.
