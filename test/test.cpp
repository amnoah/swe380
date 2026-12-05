#include "test.h"
#include "check.h"

#include "impl/change/change_test.h"
#include "impl/completeness/completeness_test.h"
#include "impl/examples/examples_test.h"
#include "impl/length/length_test.h"
#include "impl/readability/readability_test.h"
#include "impl/reuse/reuse_test.h"
#include "impl/tools/tool_test.h"

int Tester::runTests(const std::string& outputFolder) {
    CompletenessTest::runAllTests();
    ExamplesTest::runAllTests();
    LengthTest::runAllTests();
    ReadabilityTest::runAllTests();
    ChangeTest::runAllTests();
    ToolTest::runAllTests();
    ReuseTest::runAllTests();   // last, because its database tests are the slowest
    return TestReport::finish(outputFolder);
}