#include "change_test.h"

#include "evaluations/change/change_evaluator.h"
#include "test/check.h"

#include <cmath>
#include <string>

using std::string;

namespace {

const string kBase =
    "# Deploy\n"
    "Build the app.\n"
    "Run the tests.\n"
    "Push to staging.\n"
    "Check the logs.\n";

bool near(double a, double b) { return std::abs(a - b) < 0.0001; }

}

void ChangeTest::runAllTests() {
    TestReport::startSuite("Skill Change (Issue #9)");

    TestReport::startTest("Identical versions are unchanged");
    {
        auto r = SkillChangeEvaluator::compare(kBase, kBase);
        CHECK(r.type == ChangeType::Unchanged);
        CHECK(r.keptLines == 5 && r.addedLines == 0 && r.removedLines == 0);
        CHECK(near(r.retention, 1.0) && near(r.growth, 0.0));
    }

    TestReport::startTest("Whitespace, letter case and Windows line endings are ignored");
    {
        auto r = SkillChangeEvaluator::compare(kBase,
            " # DEPLOY \r\nBuild   the app.\r\nrun the tests.\r\nPush to staging.\r\nCheck the logs.\r\n");
        CHECK(r.type == ChangeType::Unchanged);
    }

    TestReport::startTest("Front matter changes are ignored");
    {
        auto r = SkillChangeEvaluator::compare("---\nname: v1\n---\n" + kBase,
                                               "---\nname: v2\ndescription: new\n---\n" + kBase);
        CHECK(r.type == ChangeType::Unchanged);
    }

    TestReport::startTest("Pure addition is an expansion");
    {
        auto r = SkillChangeEvaluator::compare(kBase, kBase + "## Example\nnpm run deploy -- --env staging\n");
        CHECK(r.type == ChangeType::Expanded);
        CHECK(r.addedLines == 2 && r.removedLines == 0);
        CHECK(near(r.growth, 0.4));
    }

    TestReport::startTest("Expansion plus a typo fix is still an expansion");
    {
        // The old version had a typo ("tets"); the new one fixes it and adds a section.
        const string oldVersion = "# Deploy\nBuild the app.\nRun the tets.\nPush to staging.\nCheck the logs.\n";
        auto r = SkillChangeEvaluator::compare(oldVersion, kBase + "## Notes\nRoll back if errors appear.\n");
        CHECK(r.type == ChangeType::Expanded);
        CHECK(r.editedLines == 1);
        CHECK(r.removedLines == 0);
        CHECK(r.addedLines == 2);
    }

    TestReport::startTest("Reworded line counts as edited, not removed plus added");
    {
        auto r = SkillChangeEvaluator::compare(kBase,
            "# Deploy\nBuild the app.\nRun all the tests.\nPush to staging.\nCheck the logs.\n");
        CHECK(r.editedLines == 1 && r.removedLines == 0 && r.addedLines == 0);
        CHECK(r.type == ChangeType::Edited);
    }

    TestReport::startTest("Mostly rewritten skill is rewritten");
    {
        auto r = SkillChangeEvaluator::compare(kBase, "# Deploy\nCompile.\nTest.\nShip.\nWatch.\n");
        CHECK(r.type == ChangeType::Rewritten);
        CHECK(r.keptLines == 1 && r.removedLines == 4);
    }

    TestReport::startTest("Removing lines is a reduction");
    {
        auto r = SkillChangeEvaluator::compare(kBase, "# Deploy\nBuild the app.\nRun the tests.\nPush to staging.\n");
        CHECK(r.type == ChangeType::Reduced);
        CHECK(r.removedLines == 1);
    }

    TestReport::startTest("Reordered steps are detected");
    {
        auto r = SkillChangeEvaluator::compare("1. Back up the data\n2. Delete the table\n",
                                               "2. Delete the table\n1. Back up the data\n");
        CHECK(r.keptLines == 2);
        CHECK(r.movedLines == 1);
        CHECK(r.type == ChangeType::Edited);
    }

    TestReport::startTest("Repeated lines are matched one-to-one");
    {
        // Repeated lines must not match the same original line twice.
        auto r = SkillChangeEvaluator::compare("Step\nStep\nDone\nEnd\nClean up\n", "Step\nDone\nEnd\nClean up\n");
        CHECK(r.keptLines == 4 && r.removedLines == 1);
        CHECK(r.type == ChangeType::Reduced);
    }

    TestReport::startTest("Empty versions");
    {
        CHECK(SkillChangeEvaluator::compare("", "First instruction\n").type == ChangeType::NewSkill);
        CHECK(SkillChangeEvaluator::compare("Old instruction\n", "").type == ChangeType::Emptied);
        CHECK(SkillChangeEvaluator::compare("", "").type == ChangeType::Unchanged);
    }

    TestReport::startTest("Fenced Python indentation is significant");
    {
        auto r = SkillChangeEvaluator::compare("```python\nif ready:\n    deploy()\n```\n",
                                               "```python\nif ready:\ndeploy()\n```\n");
        CHECK(r.type != ChangeType::Unchanged);
        CHECK(r.addedLines == 1 && r.removedLines == 1);
    }

    TestReport::startTest("Fenced command case is significant");
    {
        auto r = SkillChangeEvaluator::compare("~~~bash\ngit switch Release\n~~~\n",
                                               "~~~bash\ngit switch release\n~~~\n");
        CHECK(r.type != ChangeType::Unchanged);
        CHECK(r.editedLines == 0);
    }

    TestReport::startTest("Inline code and indented code are significant");
    {
        CHECK(SkillChangeEvaluator::compare("Switch to `Release`\n", "Switch to `release`\n").type != ChangeType::Unchanged);
        CHECK(SkillChangeEvaluator::compare("    Run()\n", "    run()\n").type != ChangeType::Unchanged);
    }

    TestReport::startTest("Reworded inline-code sentence counts as edited");
    {
        auto r = SkillChangeEvaluator::compare("There is no top-level `domain/` package\n",
                                               "No top-level `domain/` package.\n");
        CHECK(r.type == ChangeType::Edited);
        CHECK(r.editedLines == 1 && r.addedLines == 0 && r.removedLines == 0);
    }

    TestReport::startTest("Indented list prose can be reworded");
    {
        auto r = SkillChangeEvaluator::compare("    Run the tests before deployment.\n",
                                               "    Run all the tests before deployment.\n");
        CHECK(r.type == ChangeType::Edited);
        CHECK(r.editedLines == 1 && r.addedLines == 0 && r.removedLines == 0);
    }

    TestReport::startTest("Prose normalization resumes after a fence");
    {
        auto r = SkillChangeEvaluator::compare("````python\n    Run()\n```\n````\nRead this.\n",
                                               "````python\n    Run()\n```\n````\nREAD THIS.\n");
        CHECK(r.type == ChangeType::Unchanged);
    }

    TestReport::startTest("Line similarity");
    {
        CHECK(near(SkillChangeEvaluator::lineSimilarity("run the tests", "run the tests"), 1.0));
        CHECK(near(SkillChangeEvaluator::lineSimilarity("run the tests", "deploy now"), 0.0));
        CHECK(SkillChangeEvaluator::lineSimilarity("run the tests", "run all the tests") >= ChangeRules::kEditedSimilarity);
    }
}
