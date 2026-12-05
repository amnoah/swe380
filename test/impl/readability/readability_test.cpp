#include "readability_test.h"

#include <iostream>
#include "test/check.h"
#include <cmath>
#include <fstream>

#include "evaluations/readability/readability_evaluator.h"

using namespace std;

    SkillReadabilityAnalyzer analyzer;


    // Test 1: Basic text analysis
    void ReadabilityTest::testBasicAnalysis()
    {
        TestReport::startTest("Basic Text Analysis");

        string text = "The cat sat.";

        ReadabilityMetrics result = analyzer.analyze(text);

        CHECK(result.wordCount == 3);
        CHECK(result.sentenceCount == 1);
        CHECK(result.syllableCount == 3);

        cout << "Words: " << result.wordCount << endl;
        cout << "Sentences: " << result.sentenceCount << endl;
        cout << "Syllables: " << result.syllableCount << endl;
    }

    // Test 2: Empty input
    void ReadabilityTest::testEmptyInput()
    {
        TestReport::startTest("Empty Input");

        string text = "";

        ReadabilityMetrics result = analyzer.analyze(text);

        CHECK(result.wordCount == 0);
        CHECK(result.sentenceCount == 0);
        CHECK(result.syllableCount == 0);

    }

    // Test 3: Different readability metrics
    void ReadabilityTest::testReadabilityMetrics()
    {
        TestReport::startTest("Readability Metrics");

        string text =
            "The cat sat on the mat. "
            "The dog ran across the yard. "
            "The bird flew into the tree.";

        double flesch = analyzer.calculateScore(
            text, ReadabilityMetric::FleschReadingEase);

        double grade = analyzer.calculateScore(
            text, ReadabilityMetric::FleschKincaidGrade);

        double coleman = analyzer.calculateScore(
            text, ReadabilityMetric::ColemanLiauIndex);

        double ari = analyzer.calculateScore(
            text, ReadabilityMetric::AutomatedReadability);

        double fog = analyzer.calculateScore(
            text, ReadabilityMetric::GunningFogIndex);

        CHECK(std::isfinite(flesch));
        CHECK(std::isfinite(grade));
        CHECK(std::isfinite(coleman));
        CHECK(std::isfinite(ari));
        CHECK(std::isfinite(fog));

        cout << "Flesch Reading Ease: " << flesch << endl;
        cout << "Flesch-Kincaid Grade: " << grade << endl;
        cout << "Coleman-Liau Index: " << coleman << endl;
        cout << "Automated Readability: " << ari << endl;
        cout << "Gunning Fog Index: " << fog << endl;

    }

    // Test 4: Syllable counting
    void ReadabilityTest::testSyllableCounting()
    {
        TestReport::startTest("Syllable Counting");

        CHECK(SkillReadabilityAnalyzer::countSyllables("cat") == 1);
        CHECK(SkillReadabilityAnalyzer::countSyllables("beautiful") == 3);
        CHECK(SkillReadabilityAnalyzer::countSyllables("") == 0);

    }

    // Test 5: Markdown preprocessing
    void ReadabilityTest::testMarkdownPreprocessing()
    {
        TestReport::startTest("Markdown Preprocessing");

        string text =
            "# Introduction\n"
            "The cat sat on the mat.\n"
            "* The dog ran across the yard.";

        ReadabilityMetrics result = analyzer.analyze(text);

        CHECK(result.wordCount == 13);

        cout << "Words after Markdown processing: "
             << result.wordCount << endl;

    }

    // Test 6: Ignore code blocks
    void ReadabilityTest::testIgnoreCodeBlocks()
    {
        TestReport::startTest("Ignore Code Blocks");

        string text =
            "The cat sat on the mat.\n"
            "```cpp\n"
            "This code should be ignored completely.\n"
            "```\n"
            "The dog ran.";

        ReadabilityMetrics result = analyzer.analyze(text);

        CHECK(result.wordCount == 9);

        cout << "Words after removing code: "
             << result.wordCount << endl;

    }

    // Test 7: Ignore frontmatter
    void ReadabilityTest::testIgnoreFrontmatter()
    {
        TestReport::startTest("Ignore Frontmatter");

        string text =
            "---\n"
            "name: Test Skill\n"
            "description: This is metadata.\n"
            "---\n"
            "The cat sat on the mat.";

        ReadabilityMetrics result = analyzer.analyze(text);

        CHECK(result.wordCount == 6);

        cout << "Words after removing frontmatter: "
             << result.wordCount << endl;

    }

    // Test 8: File-based analysis
    void ReadabilityTest::testFileAnalysis()
    {
        TestReport::startTest("File-Based Analysis");

        ofstream file("test_skill.md");

        file << "The cat sat on the mat.";
        file.close();

        ReadabilityMetrics result =
            analyzer.analyzeFile("test_skill.md");

        CHECK(result.wordCount == 6);

        cout << "Words read from file: "
             << result.wordCount << endl;

    }

    // Test 9: Static evaluation
    void ReadabilityTest::testStaticEvaluation()
    {
        TestReport::startTest("Static Evaluation");

        string text = "The cat sat on the mat.";

        double score = SkillReadabilityAnalyzer::evaluate(
            text,
            ReadabilityMetric::FleschReadingEase
        );

        CHECK(std::isfinite(score));

        cout << "Static readability score: "
             << score << endl;

    }

    // Run all tests
    void ReadabilityTest::runAllTests()
    {
        TestReport::startSuite("Skill Readability");

        testBasicAnalysis();
        testEmptyInput();
        testReadabilityMetrics();
        testSyllableCounting();
        testMarkdownPreprocessing();
        testIgnoreCodeBlocks();
        testIgnoreFrontmatter();
        testFileAnalysis();
        testStaticEvaluation();

    }