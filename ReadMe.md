# SWE380

Welcome to our class project for SWE 380! This read me will be updated soon with more information.

# Setup Note

To get this repository working, you will need to add the "agent_skills_sample.db" file from the link below into the root
folder of the repository:

https://github.com/giuseppedestefanis/gitskills-sample/blob/main/agent_skills_sample.zip


## Research Question 2: Skill Quality Indicators

This research examines whether skill length and
the presence of examples are associated with
skill reuse and subsequent maintenance.

### Skill Length Evaluation
- Separate prose and code word counts
- Character and line counts
- Analysis of the 500-line guideline

### Examples Evaluation
- Detects examples in SKILL.md files
- Measures example presence, count, and density
- Compares two rule-based detection approaches

### Dataset
Analyzed 13,000 unique skills from the GitSkills
sample database.

### Build and Test
Works on Windows, Mac and Linux (CMake 3.16+). On Windows, use the Visual Studio Developer PowerShell
and add `-G "NMake Makefiles"` to the first command.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ctest --test-dir build --output-on-failure

You can also run the tests directly with `./build/swe380 --test` from the repository folder.
Either way, the results are written to `test_results/test_results.md` (a readable table) and
`test_results/junit.xml`. If `agent_skills_sample.db` is missing, the 7 database tests are reported
as skipped instead of failing. GitHub Actions runs the same tests on every push and shows the table on
the run's Summary page (Issue #15).

**Local verification (December 3, 2026, Windows, Release build, database present):**
- Direct C++ run: 64 passed, 0 failed, 0 skipped (`build-issues/swe380.exe --test`).
- Python regression suite: 13 passed (`python -m unittest discover -s tests -p test_issue_regressions.py -v`).
- CTest with `--timeout 300` timed out during database-dependent reuse tests. The direct report is complete, but a successful local CTest run and remote CI result have not been confirmed.

### Run Feature Extraction

    .\build\quality_export.exe .\agent_skills_sample.db .\results\skill_quality_features.csv

### Statistical Analysis

    python -m pip install -r requirements-quality.txt
    python tools/analyze_quality.py results/skill_quality_features.csv --db agent_skills_sample.db --outdir results/rq2

### Figures (Issue #10)

    python tools/make_figures.py --features skill_quality_features.csv --changes results/issue9_corrected/change_results.csv --out figures

Install dependencies with `python -m pip install -r requirements-issues.txt`.

Writes four PNGs to `figures/`, each with a CSV of the numbers behind it:
1. `1_rq2_odds_ratios.png`: all five RQ2 properties (examples, prose length, code length,
   completeness, readability) in one logistic regression against reuse
2. `2_reuse_by_feature.png`: reuse rate across groups of each property
3. `3_issue9_change_map.png` and 4. `4_issue9_change_types.png`: Issue #9 results

Flesch reading ease can fall outside 0–100. The primary analysis restricts scores to 0–100
(11,794 complete records) as a conservative detector-quality filter given concerns about sentence
counting. This is a methodological choice, not a mathematical bound. The all-finite sensitivity
analysis (12,989 complete records) preserves the direction of the associations for both reuse outcomes.
See `figures/1_rq2_readability_sensitivity.csv`. Quantile bins preserve ties, with zero code words
separated from positive code lengths; the readability panel also uses the restricted range.

### Skill changes over time (Issue #9)

Downloads the first version of a sample of skills from Git history and compares it with the collected
version. See `docs/issue9_skill_changes.md` for the method and historical results.
The corrected run compared 168 of 200 sampled skills: 50 expanded, 70 edited, 24 rewritten,
1 reduced and 23 unchanged. Median lexical retention was 98% and median line growth was +4%.
A single review of 33 pairs agreed with the evaluator on 27 (81.82%; Cohen's kappa 0.7640).
This is reviewer–evaluator agreement, not inter-human reliability. See the methodology document
for limitations, review assistance disclosure and reproduction commands.

Corrected results are in `results/issue9_corrected/`; the original 176 comparisons remain in
`results/issue9/` as the pre-fix baseline. Use the corrected results for Figures 3 and 4.

### Current Status
- Feature extraction completed
- 13,000 skills analyzed
- Local automated tests: 64 C++ and 13 Python passed directly; CTest timed out at 300 seconds.
- Statistical analysis completed
- Manual example validation remains pending
- Issue #9: corrected historical analysis and single-reviewer scoring completed; independent second review not performed.
- Issue #10: four research figures and supporting CSVs regenerated using the corrected historical results.
- Issue #15: local test report generated; remote CI verification pending.

Results are observational and do not establish
causation. Detector accuracy requires human validation.
