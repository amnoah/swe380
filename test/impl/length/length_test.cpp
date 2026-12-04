#include "length_test.h"
#include "evaluations/length/length_evaluator.h"
#include "evaluations/shared/markdown_utils.h"
#include "test/check.h"
#include <cmath>
#include <iostream>

using namespace std;

void LengthTest::runAllTests() {

    TestReport::startSuite("Length");

    TestReport::startTest("Basic processing");

    const std::string sample = "---\nname: testing\ndescription: ignored\n---\n# Testing\nRun pytest.\n\n## Examples\n```bash\npytest tests/\n```\n";
    auto a = SkillLengthEvaluator::evaluate(sample);
    CHECK(a.lineCount == 7);
    CHECK(a.totalFileLineCount == 11);
    CHECK(a.wordCount == a.proseWordCount + a.codeWordCount);
    CHECK(a.codeWordCount == 2);
    CHECK(a.proseWordCount > 0);
    CHECK(a.codeLineCount == 1);
    CHECK(a.wordCount > 0);
    CHECK(a.characterCount >= a.wordCount);

    TestReport::startTest("Yaml Stripping");

    auto noFront = SkillLengthEvaluator::evaluate("---\nfoo\nbar\n");
    CHECK(noFront.lineCount == 3); // Missing closing YAML delimiter is NOT stripped.

    TestReport::startTest("UTF Handling");

    auto utf8 = SkillLengthEvaluator::evaluate("café नमस्ते\n");
    CHECK(utf8.characterCount < utf8.byteCount);
    CHECK(utf8.wordCount == 2);

    TestReport::startTest("Empty Skills");

    auto empty = SkillLengthEvaluator::evaluate("");
    CHECK(empty.wordCount == 0 && empty.lineCount == 0);

    TestReport::startTest("Addl Metadata");

    auto mix = SkillLengthEvaluator::evaluate("---\nname: x\n---\nDescribe this task.\n```py\nprint(123)\n```\nMore prose.\n");
    CHECK(mix.proseWordCount == 5);
    CHECK(mix.codeWordCount == 2);
    CHECK(mix.wordCount == 7);
    CHECK(mix.totalFileLineCount == 8);


}
