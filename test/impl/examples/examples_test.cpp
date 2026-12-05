#include "examples_test.h"
#include "evaluations/examples/example_evaluator.h"
#include "evaluations/shared/markdown_utils.h"
#include "test/check.h"
#include <cmath>
#include <iostream>

using namespace std;

void ExamplesTest::runAllTests() {

    TestReport::startSuite("Examples");

    TestReport::startTest("Basic processing");

    const std::string sample = "---\nname: testing\ndescription: ignored\n---\n# Testing\nRun pytest.\n\n## Examples\n```bash\npytest tests/\n```\n";
    auto examples = SkillExampleEvaluator::evaluate(sample, 11);
    CHECK(examples.hasExamples);
    CHECK(examples.exampleCount == 1);
    CHECK(examples.exampleCodeBlocks == 1);
    CHECK(examples.exampleSections == 1);
    CHECK(examples.examplesPer1000Words > 0);

    TestReport::startTest("Non-example Code Blocks");

    auto plain = SkillExampleEvaluator::evaluate("# Simple\nRun pytest to test code.\n```bash\npytest tests/\n```\n", 10);
    CHECK(!plain.hasExamples); // A code block alone is not necessarily an example.
    CHECK(plain.exampleCodeBlocks == 0);

    TestReport::startTest("Example code blocks");

    auto adjacent = SkillExampleEvaluator::evaluate("Use the following, for example:\n~~~sh\nls\n~~~\n", 10);
    CHECK(adjacent.exampleCount == 1);

    TestReport::startTest("In-line Example");

    auto inlineSample = SkillExampleEvaluator::evaluate("Example: `pytest tests/`\n", 3);
    CHECK(inlineSample.exampleCount == 1);

    TestReport::startTest("No code block");

    auto negativeHeader = SkillExampleEvaluator::evaluate("# Sample Size Estimation\nThere are no demonstrations.\n", 7);
    CHECK(negativeHeader.exampleCount == 0);

    TestReport::startTest("Non-example data");

    auto negativeCode = SkillExampleEvaluator::evaluate("sample_rate: 500\n", 2);
    CHECK(negativeCode.exampleCount == 0);

    TestReport::startTest("Linux commands example");

    auto bold = SkillExampleEvaluator::evaluate("**Example:** `ls`\n", 2);
    CHECK(bold.exampleCount == 1);


}