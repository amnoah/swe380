#ifndef SWE380_CHANGE_EVALUATOR_H
#define SWE380_CHANGE_EVALUATOR_H

#include <cstddef>
#include <string>

/*
 * Issue #9 - did a skill get expanded between two versions?
 *
 * Give it an OLDER and a NEWER version of the SAME skill file (for example the
 * first and latest commit of one SKILL.md). It compares them line by line and
 * measures lexical retention and how much new material was added (not preservation of meaning).
 *
 * It does NOT decide whether the new version is better. Expansion is a
 * description of what changed, not a quality judgement.
 */

enum class ChangeType {
    Unchanged,   // same lines in the same order (prose whitespace and letter case ignored; code compared exactly)
    Expanded,    // kept most of the old skill AND grew noticeably
    Reduced,     // kept most of the old skill AND shrank noticeably
    Edited,      // changes that are neither a clear expansion nor a rewrite
    Rewritten,   // less than half of the old skill is still there
    NewSkill,    // old version was empty
    Emptied      // new version is empty
};

struct ChangeResult {
    ChangeType type = ChangeType::Unchanged;

    std::size_t oldLines = 0;      // non-blank lines in the old version (front matter skipped)
    std::size_t newLines = 0;

    std::size_t keptLines = 0;     // identical in both versions
    std::size_t editedLines = 0;   // old line still there but reworded (similar enough)
    std::size_t addedLines = 0;    // brand-new lines
    std::size_t removedLines = 0;  // old lines with no match at all
    std::size_t movedLines = 0;    // kept lines that changed position

    double retention = 0.0;        // (kept + edited) / oldLines  -> lexical retention, not preservation of meaning
    double growth = 0.0;           // (newLines - oldLines) / oldLines  -> +0.40 means 40% longer
};

namespace ChangeRules {
    // Fixed before looking at any results. Change them only with the team's agreement.
    constexpr double kEditedSimilarity = 0.6;   // word overlap needed to call a line "edited"
    constexpr double kMostlyKept       = 0.8;   // retention needed for expanded / reduced
    constexpr double kRewritten        = 0.5;   // retention below this = rewritten
    constexpr double kGrowthNeeded     = 0.10;  // 10% more lines = expanded, 10% fewer = reduced
}

class SkillChangeEvaluator {
public:
    static ChangeResult compare(const std::string& olderVersion,
                                const std::string& newerVersion);

    static const char* typeName(ChangeType type);

    // Exposed for the tests: share of words two lines have in common (0..1).
    static double lineSimilarity(const std::string& a, const std::string& b);
};

#endif // SWE380_CHANGE_EVALUATOR_H
