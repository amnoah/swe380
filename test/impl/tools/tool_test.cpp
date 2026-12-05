#include "tool_test.h"
#include "evaluations/tools/tool_evaluator.h"
#include "test/check.h"

void ToolTest::runAllTests() {

    TestReport::startSuite("Tool References");

    TestReport::startTest("Basic Tool References");

    auto basic = SkillToolEvaluator::evaluate("Python Docker Git");
    CHECK(basic.totalReferences == 3);
    CHECK(basic.uniqueTools == 3);

    TestReport::startTest("Repeated Tool References");

    auto repeated = SkillToolEvaluator::evaluate("Python Python Docker");
    CHECK(repeated.totalReferences == 3);
    CHECK(repeated.uniqueTools == 2);

    TestReport::startTest("Case Insensitivity");

    auto casing = SkillToolEvaluator::evaluate("Python PYTHON python");
    CHECK(casing.totalReferences == 3);
    CHECK(casing.uniqueTools == 1);

    TestReport::startTest("Partial Word Matching");

    auto partial = SkillToolEvaluator::evaluate("JavaScript");
    CHECK(partial.totalReferences == 1);
    CHECK(partial.toolCounts.count("java") == 0);

    TestReport::startTest("Empty Skills");

    auto empty = SkillToolEvaluator::evaluate("");
    CHECK(empty.totalReferences == 0);
    CHECK(empty.uniqueTools == 0);
}