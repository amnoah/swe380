# Issue #9: how skills change between their first version and the collected version

Sampled 200 skills with 2+ commits (seed 380). 168 had a first version and the exact collected version (checked against the database's file_sha).

| Fetch result | Skills |
|---|---:|
| ok | 168 |
| clone_failed | 19 |
| no_history | 8 |
| fewer_than_2_commits | 3 |
| file_read_failed | 2 |

**25 of 173 tracked file histories (14%) indicated deletion.** This does not establish that the skill is absent from the repository; it may have moved or been renamed.

## Change labels

| Label | Skills | Share |
|---|---:|---:|
| expanded | 50 | 30% |
| edited | 70 | 42% |
| rewritten | 24 | 14% |
| reduced | 1 | 1% |
| unchanged | 23 | 14% |

Median retention 0.98; median growth +4%. Skills whose first version was a stub of under 5 lines (very large growth): 4.

## What changed, by label

| Label | Skills | Gained examples | Completeness went up | Completeness went down | Median word growth |
|---|---:|---:|---:|---:|---:|
| expanded | 50 | 1 | 11 | 10 | +62% |
| edited | 70 | 1 | 7 | 2 | +6% |
| rewritten | 24 | 3 | 13 | 8 | +18% |
| reduced | 1 | 0 | 0 | 0 | -6% |
| unchanged | 23 | 0 | 1 | 0 | +0% |

## Which skills were expanded? (exploratory, small sample)

| Group | Skills | Expanded | Rate | 95% CI |
|---|---:|---:|---:|---|
| All | 168 | 50 | 30% | 23%–37% |
| First version had examples | 17 | 7 | 41% | 22%–64% |
| First version had no examples | 151 | 43 | 28% | 22%–36% |
| First version shorter than median | 84 | 26 | 31% | 22%–41% |
| First version longer than median | 84 | 24 | 29% | 20%–39% |

These exploratory intervals overlap; they do not establish a difference or equivalence between groups.

## Limits

- Only skills with 2+ commits can be studied (982 of 13,000 unique skills, 7.6%), so this is not a random sample of all skills.
- Labels describe *how much* changed, not whether the new version is better.
- Thresholds were fixed before looking at results: retention >= 0.8 and growth >= 10% = expanded; retention < 0.5 = rewritten.
- Labels are not yet checked against human judgement. See validation_sheet.csv.
