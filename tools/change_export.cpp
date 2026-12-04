/*
 * change_export.cpp - Issue #9
 *
 * Reads the old/new skill versions saved by tools/fetch_skill_history.py,
 * compares each pair with SkillChangeEvaluator, and also measures how the RQ2
 * quality indicators moved between the two versions (length, examples,
 * completeness, readability). Writes one CSV row per skill.
 *
 * Usage:
 *     change_export history/pairs.tsv history/versions results/change_results.csv
 */

#include "evaluations/change/change_evaluator.h"
#include "evaluations/completeness/completeness_evaluator.h"
#include "evaluations/examples/example_evaluator.h"
#include "evaluations/length/length_evaluator.h"
#include "evaluations/readability/readability_evaluator.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Indicators {
    std::size_t words = 0;
    std::size_t examples = 0;
    bool hasExamples = false;
    double completeness = 0.0;
    double flesch = 0.0;
};

Indicators measure(const std::string& skill) {
    static SkillReadabilityAnalyzer readability;
    Indicators result;
    const LengthMetrics length = SkillLengthEvaluator::evaluate(skill);
    const ExampleMetrics examples = SkillExampleEvaluator::evaluate(skill, length.wordCount);
    result.words = length.wordCount;
    result.examples = examples.exampleCount;
    result.hasExamples = examples.hasExamples;
    result.completeness = evaluateSkillCompleteness(skill);
    result.flesch = readability.calculateScore(skill, ReadabilityMetric::FleschReadingEase);
    return result;
}

std::vector<std::string> splitTabs(std::string line) {
    if (!line.empty() && line.back() == '\r') line.pop_back();   // file saved with Windows line endings
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, '\t')) fields.push_back(field);
    return fields;
}

bool readFile(const std::string& path, std::string& contents) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::stringstream buffer;
    buffer << file.rdbuf();
    contents = buffer.str();
    return true;
}

std::string quoted(const std::string& text) {
    std::string out = "\"";
    for (char c : text) out += (c == '"') ? std::string("\"\"") : std::string(1, c);
    return out + "\"";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "usage: change_export <pairs.tsv> <versions folder> <output.csv>\n";
        return 1;
    }
    const std::string pairsPath = argv[1];
    const std::string versionsFolder = argv[2];
    const std::string outputPath = argv[3];

    std::ifstream pairs(pairsPath);
    if (!pairs) {
        std::cerr << "Could not open " << pairsPath << "\n";
        return 1;
    }

    // The header row tells us which column is which.
    std::string line;
    std::getline(pairs, line);
    std::map<std::string, std::size_t> column;
    const std::vector<std::string> header = splitTabs(line);
    for (std::size_t i = 0; i < header.size(); ++i) column[header[i]] = i;
    for (const char* needed : {"id", "repo", "path", "status", "old_date", "new_date", "still_exists_today"}) {
        if (!column.count(needed)) {
            std::cerr << "pairs.tsv is missing the column: " << needed << "\n";
            return 1;
        }
    }

    std::ofstream out(outputPath);
    if (!out) {
        std::cerr << "Could not create " << outputPath << "\n";
        return 1;
    }
    out << "id,repo,path,change_type,old_lines,new_lines,kept_lines,edited_lines,added_lines,"
           "removed_lines,moved_lines,retention,growth,old_words,new_words,old_examples,new_examples,"
           "old_has_examples,new_has_examples,old_completeness,new_completeness,old_flesch,new_flesch,"
           "old_date,new_date,still_exists_today\n";
    out << std::fixed << std::setprecision(4);

    int written = 0, skipped = 0;
    while (std::getline(pairs, line)) {
        const std::vector<std::string> row = splitTabs(line);
        if (row.size() < header.size() || row[column["status"]] != "ok") {
            ++skipped;
            continue;
        }

        const std::string id = row[column["id"]];
        std::string olderVersion, newerVersion;
        if (!readFile(versionsFolder + "/" + id + "_old.md", olderVersion) ||
            !readFile(versionsFolder + "/" + id + "_new.md", newerVersion)) {
            ++skipped;
            continue;
        }

        const ChangeResult change = SkillChangeEvaluator::compare(olderVersion, newerVersion);
        const Indicators before = measure(olderVersion);
        const Indicators after = measure(newerVersion);

        out << id << ',' << quoted(row[column["repo"]]) << ',' << quoted(row[column["path"]]) << ','
            << SkillChangeEvaluator::typeName(change.type) << ','
            << change.oldLines << ',' << change.newLines << ',' << change.keptLines << ','
            << change.editedLines << ',' << change.addedLines << ',' << change.removedLines << ','
            << change.movedLines << ',' << change.retention << ',' << change.growth << ','
            << before.words << ',' << after.words << ','
            << before.examples << ',' << after.examples << ','
            << before.hasExamples << ',' << after.hasExamples << ','
            << before.completeness << ',' << after.completeness << ','
            << before.flesch << ',' << after.flesch << ','
            << row[column["old_date"]] << ',' << row[column["new_date"]] << ','
            << row[column["still_exists_today"]] << '\n';
        ++written;
    }

    std::cout << "Compared " << written << " skill version pairs (" << skipped
              << " rows skipped because the fetch failed).\nWrote " << outputPath << "\n";
    return 0;
}
