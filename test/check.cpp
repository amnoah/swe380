#include "check.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace {

struct TestCase {
    std::string suite;
    std::string name;
    int checksRun = 0;
    std::vector<std::string> failures;  // one message per failed CHECK
    std::string skippedBecause;         // empty unless the test was skipped
    bool resultPrinted = false;

    bool failed() const { return !failures.empty(); }
    bool skipped() const { return !skippedBecause.empty(); }
};

std::vector<TestCase> allTests;
std::string currentSuite = "General";

// Prints PASS / FAIL / SKIPPED for the test that just ended (only once).
void printResultOfLastTest() {
    if (allTests.empty() || allTests.back().resultPrinted) return;
    TestCase& last = allTests.back();
    last.resultPrinted = true;
    if (last.skipped()) std::cout << "SKIPPED (" << last.skippedBecause << ")\n";
    else if (last.failed()) std::cout << "FAIL (" << last.failures.size() << " check(s) failed)\n";
    else std::cout << "PASS\n";
}

std::string xmlEscape(const std::string& text) {
    std::string out;
    for (char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default: out += c;
        }
    }
    return out;
}

std::string today() {
    std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", std::localtime(&now));
    return buffer;
}

void writeMarkdown(const std::string& path, int passed, int failed, int skipped) {
    std::ofstream out(path);
    out << "# Test results\n\n";
    out << "Run on " << today() << ".\n\n";
    out << "| Result | Tests |\n|---|---:|\n";
    out << "| Passed | " << passed << " |\n| Failed | " << failed << " |\n| Skipped | " << skipped << " |\n\n";

    out << "| Suite | Test | Checks | Result |\n|---|---|---:|---|\n";
    for (const auto& test : allTests) {
        std::string result = test.skipped() ? "skipped: " + test.skippedBecause
                           : test.failed()  ? "**FAILED**"
                                            : "passed";
        out << "| " << test.suite << " | " << test.name << " | " << test.checksRun << " | " << result << " |\n";
    }

    if (failed > 0) {
        out << "\n## Failures\n\n";
        for (const auto& test : allTests) {
            for (const auto& message : test.failures) {
                out << "- " << test.suite << " / " << test.name << ": `" << message << "`\n";
            }
        }
    }
}

void writeJUnit(const std::string& path, int failed, int skipped) {
    // JUnit XML is the format GitHub Actions and most CI tools understand.
    std::ofstream out(path);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<testsuite name=\"swe380\" tests=\"" << allTests.size() << "\" failures=\"" << failed
        << "\" skipped=\"" << skipped << "\">\n";
    for (const auto& test : allTests) {
        out << "  <testcase classname=\"" << xmlEscape(test.suite) << "\" name=\"" << xmlEscape(test.name) << "\">";
        if (test.skipped()) {
            out << "<skipped message=\"" << xmlEscape(test.skippedBecause) << "\"/>";
        }
        for (const auto& message : test.failures) {
            out << "<failure message=\"" << xmlEscape(message) << "\"/>";
        }
        out << "</testcase>\n";
    }
    out << "</testsuite>\n";
}

} // namespace

void TestReport::startSuite(const std::string& name) {
    printResultOfLastTest();
    currentSuite = name;
    std::cout << "\n=================================\n " << name
              << " TESTS\n=================================\n";
}

void TestReport::startTest(const std::string& name) {
    printResultOfLastTest();
    TestCase test;
    test.suite = currentSuite;
    test.name = name;
    allTests.push_back(test);
    std::cout << "\nTest: " << name << "\n";
}

void TestReport::check(bool passed, const char* expression, const char* file, int line) {
    if (allTests.empty()) startTest("(unnamed)");
    TestCase& test = allTests.back();
    ++test.checksRun;
    if (!passed) {
        std::string message = std::string(expression) + "  at " + file + ":" + std::to_string(line);
        test.failures.push_back(message);
        std::cout << "  FAILED CHECK: " << message << "\n";
    }
}

void TestReport::skipTest(const std::string& name, const std::string& reason) {
    startTest(name);
    allTests.back().skippedBecause = reason;
}

void TestReport::skipSuite(const std::string& reason) {
    skipTest("(whole suite)", reason);
}

int TestReport::finish(const std::string& outputFolder) {
    printResultOfLastTest();

    int passed = 0, failed = 0, skipped = 0;
    for (const auto& test : allTests) {
        if (test.skipped()) ++skipped;
        else if (test.failed()) ++failed;
        else ++passed;
    }

    std::cout << "\n=================================\n"
              << " TEST SUMMARY: " << passed << " passed, " << failed << " failed, "
              << skipped << " skipped\n=================================\n";

    std::filesystem::create_directories(outputFolder);
    writeMarkdown(outputFolder + "/test_results.md", passed, failed, skipped);
    writeJUnit(outputFolder + "/junit.xml", failed, skipped);
    std::cout << "Reports written to " << outputFolder << "/test_results.md and junit.xml\n";

    return failed == 0 ? 0 : 1;
}
