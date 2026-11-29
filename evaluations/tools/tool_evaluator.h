
//
// Created by maxba on 11/29/2026.
//

#ifndef SWE380_TOOL_EVALUATOR_H
#define SWE380_TOOL_EVALUATOR_H

#include <string>
#include <map>

struct ToolMetrics {
    int totalReferences = 0;
    int uniqueTools = 0;

    std::map<std::string, int> toolCounts;
};

class SkillToolEvaluator {
public:
    static ToolMetrics evaluate(const std::string& rawMarkdown);
};

#endif // SWE380_TOOL_EVALUATOR_H
