#include "test/impl/change/change_test.h"
#include "test/check.h"
int main(int argc, char** argv) { ChangeTest::runAllTests(); return TestReport::finish(argc > 1 ? argv[1] : "test_results/standalone_change"); }
