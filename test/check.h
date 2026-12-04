#ifndef SWE380_CHECK_H
#define SWE380_CHECK_H

#include <string>

/*
 * Issue #15 - get test results.
 *
 * assert() stops the whole program at the first failure, and it is switched
 * off completely in Release builds, so a broken test can still "pass".
 * CHECK() records the result instead, keeps going, and works in every build.
 * At the end TestReport prints a summary and writes it to files.
 *
 *     TestReport::startSuite("Length");
 *     TestReport::startTest("Empty skills");
 *     CHECK(result.wordCount == 0);
 */
#define CHECK(condition) TestReport::check((condition), #condition, __FILE__, __LINE__)

class TestReport {
public:
    static void startSuite(const std::string& name);
    static void startTest(const std::string& name);
    static void check(bool passed, const char* expression, const char* file, int line);

    // Mark the rest of the current suite as skipped (e.g. the database file is missing).
    static void skipTest(const std::string& name, const std::string& reason);
    static void skipSuite(const std::string& reason);

    // Prints the summary, writes test_results.md and junit.xml into outputFolder,
    // and returns the exit code: 0 if nothing failed, 1 otherwise.
    static int finish(const std::string& outputFolder);
};

#endif // SWE380_CHECK_H
