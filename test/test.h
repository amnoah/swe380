#ifndef SWE380_TEST_H
#define SWE380_TEST_H

#include <string>

class Tester
{
    public:
        // Runs every test suite, writes the reports into outputFolder,
        // and returns 0 if everything passed (1 if anything failed).
        static int runTests(const std::string& outputFolder = "test_results");
};

#endif //SWE380_TEST_H
