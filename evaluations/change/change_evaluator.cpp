#include "change_evaluator.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <sstream>
#include <vector>

namespace {

// Lower-case prose and squash runs of spaces.
std::string normalize(const std::string& line) {
    std::string out;
    bool pendingSpace = false;
    for (unsigned char ch : line) {
        if (std::isspace(ch)) {
            pendingSpace = !out.empty();
            continue;
        }
        if (pendingSpace) out += ' ';
        pendingSpace = false;
        out += static_cast<char>(std::tolower(ch));
    }
    return out;
}

struct ContentLine {
    std::string text;
    bool exactOnly;
    bool fenced;
};

// Recognize Markdown fences (backticks or tildes, at least three characters).
std::size_t fenceLength(const std::string& line, char marker) {
    std::size_t pos = line.find_first_not_of(' ');
    if (pos == std::string::npos || pos > 3) return 0;
    std::size_t end = pos;
    while (end < line.size() && line[end] == marker) ++end;
    return end - pos >= 3 ? end - pos : 0;
}

// Skip YAML front matter and blank lines; preserve code-sensitive text.
std::vector<ContentLine> contentLines(const std::string& text) {
    std::vector<std::string> lines;
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }

    std::size_t start = 0;
    if (!lines.empty() && normalize(lines[0]) == "---") {
        for (std::size_t i = 1; i < lines.size(); ++i) {
            if (normalize(lines[i]) == "---") {
                start = i + 1;
                break;
            }
        }
    }

    std::vector<ContentLine> result;
    char activeFence = 0;
    std::size_t activeLength = 0;
    for (std::size_t i = start; i < lines.size(); ++i) {
        const auto& raw = lines[i];
        if (normalize(raw).empty()) continue;
        bool exact = activeFence != 0;
        if (activeFence) {
            const auto length = fenceLength(raw, activeFence);
            const auto pos = raw.find_first_not_of(' ');
            if (length >= activeLength && raw.find_first_not_of(" \t", pos + length) == std::string::npos) {
                activeFence = 0;
                activeLength = 0;
            }
        } else {
            for (char marker : {'`', '~'}) {
                const auto length = fenceLength(raw, marker);
                if (length) {
                    activeFence = marker;
                    activeLength = length;
                    exact = true;
                    break;
                }
            }
        }
        // Only fenced code blocks opt out of fuzzy matching. Inline code and
        // indentation still matter for exact matching, but prose can be reworded.
        const bool fenced = exact;
        exact = exact || raw.compare(0, 4, "    ") == 0 || raw.find('`') != std::string::npos
            || (raw.find_first_not_of(" \t") != std::string::npos && raw.substr(0, raw.find_first_not_of(" \t")).find('\t') != std::string::npos);
        result.push_back({exact ? raw : normalize(raw), exact, fenced});
    }
    return result;
}

std::set<std::string> wordsOf(const std::string& line) {
    std::set<std::string> words;
    std::string word;
    for (unsigned char ch : line + " ") {
        if (std::isalnum(ch) || ch >= 128) {
            word += static_cast<char>(ch);
        } else if (!word.empty()) {
            words.insert(word);
            word.clear();
        }
    }
    return words;
}

// The longest increasing subsequence of kept line positions identifies
// how many retained lines are still in their original relative order.
std::size_t longestIncreasingSubsequence(const std::vector<std::size_t>& values) {
    std::vector<std::size_t> tails;
    for (std::size_t value : values) {
        auto it = std::lower_bound(tails.begin(), tails.end(), value);
        if (it == tails.end()) tails.push_back(value);
        else *it = value;
    }
    return tails.size();
}

ChangeType decideType(const ChangeResult& r) {
    using namespace ChangeRules;

    if (r.oldLines == 0 && r.newLines == 0) return ChangeType::Unchanged;
    if (r.oldLines == 0) return ChangeType::NewSkill;
    if (r.newLines == 0) return ChangeType::Emptied;
    if (r.editedLines == 0 && r.addedLines == 0 && r.removedLines == 0) {
        // Reordered steps still count as a change.
        return r.movedLines > 0 ? ChangeType::Edited : ChangeType::Unchanged;
    }

    if (r.retention < kRewritten) return ChangeType::Rewritten;
    if (r.retention >= kMostlyKept && r.growth >= kGrowthNeeded) return ChangeType::Expanded;
    if (r.retention >= kMostlyKept && r.growth <= -kGrowthNeeded) return ChangeType::Reduced;
    return ChangeType::Edited;
}

} // namespace

double SkillChangeEvaluator::lineSimilarity(const std::string& a, const std::string& b) {
    // Dice coefficient on the sets of words: 2 * shared / (wordsA + wordsB).
    const std::set<std::string> wordsA = wordsOf(normalize(a));
    const std::set<std::string> wordsB = wordsOf(normalize(b));
    if (wordsA.empty() && wordsB.empty()) return normalize(a) == normalize(b) ? 1.0 : 0.0;
    if (wordsA.empty() || wordsB.empty()) return 0.0;

    std::size_t shared = 0;
    for (const auto& word : wordsA) {
        if (wordsB.count(word)) ++shared;
    }
    return 2.0 * shared / (wordsA.size() + wordsB.size());
}

ChangeResult SkillChangeEvaluator::compare(const std::string& olderVersion,
                                           const std::string& newerVersion) {
    const auto oldLines = contentLines(olderVersion);
    const auto newLines = contentLines(newerVersion);

    ChangeResult result;
    result.oldLines = oldLines.size();
    result.newLines = newLines.size();

    // Step 1: match identical lines one-to-one and remember their original positions.
    std::map<std::pair<bool, std::string>, std::vector<std::size_t>> oldPositions;
    for (std::size_t i = 0; i < oldLines.size(); ++i) {
        oldPositions[{oldLines[i].exactOnly, oldLines[i].text}].push_back(i);
    }

    std::vector<bool> oldMatched(oldLines.size(), false);
    std::vector<std::size_t> keptOldPositionsInNewOrder;
    std::vector<ContentLine> unmatchedNew;

    for (const auto& line : newLines) {
        auto found = oldPositions.find({line.exactOnly, line.text});
        if (found != oldPositions.end() && !found->second.empty()) {
            const std::size_t oldIndex = found->second.front();
            found->second.erase(found->second.begin());
            oldMatched[oldIndex] = true;
            keptOldPositionsInNewOrder.push_back(oldIndex);
        } else {
            unmatchedNew.push_back(line);
        }
    }
    result.keptLines = keptOldPositionsInNewOrder.size();
    result.movedLines = result.keptLines - longestIncreasingSubsequence(keptOldPositionsInNewOrder);

    // Step 2: match reworded lines by lexical similarity. Changed fenced code
    // is counted as removed/added; inline-code sentences can still be edited.
    std::vector<bool> newUsed(unmatchedNew.size(), false);
    for (std::size_t i = 0; i < oldLines.size(); ++i) {
        if (oldMatched[i]) continue;

        double bestScore = 0.0;
        std::size_t bestIndex = 0;
        for (std::size_t j = 0; j < unmatchedNew.size(); ++j) {
            if (newUsed[j] || oldLines[i].fenced || unmatchedNew[j].fenced) continue;
            const double score = lineSimilarity(oldLines[i].text, unmatchedNew[j].text);
            if (score > bestScore) {
                bestScore = score;
                bestIndex = j;
            }
        }

        if (bestScore >= ChangeRules::kEditedSimilarity) {
            newUsed[bestIndex] = true;
            ++result.editedLines;
        } else {
            ++result.removedLines;
        }
    }
    result.addedLines = unmatchedNew.size() - result.editedLines;

    // Step 3: calculate lexical retention, growth and change type.
    if (result.oldLines > 0) {
        result.retention = static_cast<double>(result.keptLines + result.editedLines) / result.oldLines;
        result.growth = (static_cast<double>(result.newLines) - result.oldLines) / result.oldLines;
    }
    result.type = decideType(result);
    return result;
}

const char* SkillChangeEvaluator::typeName(ChangeType type) {
    switch (type) {
        case ChangeType::Unchanged: return "unchanged";
        case ChangeType::Expanded:  return "expanded";
        case ChangeType::Reduced:   return "reduced";
        case ChangeType::Edited:    return "edited";
        case ChangeType::Rewritten: return "rewritten";
        case ChangeType::NewSkill:  return "new_skill";
        case ChangeType::Emptied:   return "emptied";
    }
    return "unknown";
}
