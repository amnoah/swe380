#include "reuse_test.h"

#include <iostream>
#include "test/check.h"
#include <cmath>
#include <fstream>
#include <stdexcept>

#include "evaluations/reuse/reuse_evaluator.h"

using namespace std;

const string dbPath = "agent_skills_sample.db";

    // Test 1: Database connection
    void ReuseTest::testDatabaseConnection()
    {
        TestReport::startTest("Database Connection");

        GitSkillsDatabaseParser parser(dbPath);

        CHECK(parser.isOpen());

        cout << "Database connected successfully." << endl;
    }

    // Test 2: Artifact count
    void ReuseTest::testArtifactCount()
    {
        TestReport::startTest("Artifact Count");

        GitSkillsDatabaseParser parser(dbPath);

        CHECK(parser.isOpen());

        int64_t count = parser.getArtifactCount();

        CHECK(count >= 0);

        cout << "Total artifacts: " << count << endl;
    }

    // Test 3: Retrieve skills by repository
    void ReuseTest::testGetSkillsByRepository()
    {
        TestReport::startTest("Skills By Repository");

        GitSkillsDatabaseParser parser(dbPath);

        CHECK(parser.isOpen());

        vector<string> repos = parser.getMultiSkillRepositories(1);

        if (!repos.empty())
        {
            vector<SkillOccurrence> skills =
                parser.getSkillsByRepository(repos[0]);

            CHECK(!skills.empty());

            cout << "Repository: " << repos[0] << endl;
            cout << "Skills found: " << skills.size() << endl;
        }

    }

    // Test 4: Multi-skill repositories
    void ReuseTest::testMultiSkillRepositories()
    {
        TestReport::startTest("Multi-Skill Repositories");

        GitSkillsDatabaseParser parser(dbPath);

        CHECK(parser.isOpen());

        vector<string> repos =
            parser.getMultiSkillRepositories(10);

        for (const auto& repo : repos)
        {
            cout << "Repository: " << repo << endl;
        }

        CHECK(repos.size() <= 10);

        cout << "Repositories found: " << repos.size() << endl;
    }

    // Test 5: Identical text similarity
    void ReuseTest::testSimilarityIdenticalText()
    {
        TestReport::startTest("Identical Text Similarity");

        string text =
            "This skill provides instructions for analyzing text "
            "and processing information efficiently.";

        double similarity =
            SkillReuseAnalyzer::calculateSimilarity(text, text);

        CHECK(similarity == 1.0);

        cout << "Similarity: " << similarity << endl;
    }

    // Test 6: Different text similarity
    void ReuseTest::testSimilarityDifferentText()
    {
        TestReport::startTest("Different Text Similarity");

        string text1 =
            "This skill explains how to analyze documents and process text.";

        string text2 =
            "Completely unrelated information about cooking dinner.";

        double similarity =
            SkillReuseAnalyzer::calculateSimilarity(text1, text2);

        CHECK(similarity >= 0.0);
        CHECK(similarity <= 1.0);

        cout << "Similarity: " << similarity << endl;
    }

    // Test 7: Near-match similarity
    void ReuseTest::testSimilarityNearMatch()
    {
        TestReport::startTest("Near-Match Similarity");

        string text1 =
            "This skill provides instructions for analyzing text "
            "and processing information efficiently.";

        string text2 =
            "This skill provides instructions for analyzing text "
            "and processing information effectively.";

        double similarity =
            SkillReuseAnalyzer::calculateSimilarity(text1, text2);

        CHECK(similarity > 0.0);
        CHECK(similarity < 1.0);

        cout << "Near-match similarity: " << similarity << endl;
    }

    // Test 8: Frontmatter removal
    void ReuseTest::testFrontmatterRemoval()
    {
        TestReport::startTest("Frontmatter Removal");

        string text1 =
            "---\n"
            "name: Skill One\n"
            "description: First description\n"
            "---\n"
            "This skill explains how to analyze text.";

        string text2 =
            "---\n"
            "name: Skill Two\n"
            "description: Different description\n"
            "---\n"
            "This skill explains how to analyze text.";

        double withFrontmatter =
            SkillReuseAnalyzer::calculateSimilarity(
                text1, text2, false);

        double withoutFrontmatter =
            SkillReuseAnalyzer::calculateSimilarity(
                text1, text2, true);

        CHECK(withoutFrontmatter == 1.0);
        CHECK(withFrontmatter < withoutFrontmatter);

        cout << "Similarity with frontmatter: "
             << withFrontmatter << endl;

        cout << "Similarity without frontmatter: "
             << withoutFrontmatter << endl;

    }

    // Test 9: Survival rate calculation
    void ReuseTest::testSurvivalRate()
    {
        TestReport::startTest("Survival Rate");

        double activeRate =
            SkillReuseAnalyzer::calculateSurvivalRate(
                "2026-07-01T00:00:00Z",
                "2026-07-20T00:00:00Z",
                "2026-07-31T23:59:59Z");

        double droppedRate =
            SkillReuseAnalyzer::calculateSurvivalRate(
                "2025-01-01T00:00:00Z",
                "2025-02-01T00:00:00Z",
                "2026-07-31T23:59:59Z");

        CHECK(activeRate >= 0.0 && activeRate <= 1.0);
        CHECK(droppedRate >= 0.0 && droppedRate <= 1.0);

        cout << "Active survival rate: "
             << activeRate << endl;

        cout << "Dropped survival rate: "
             << droppedRate << endl;

    }

    // Test 10: Analyze repository reuse
    void ReuseTest::testAnalyzeRepositoryReuse()
    {
        TestReport::startTest("Repository Reuse Analysis");

        SkillReuseAnalyzer analyzer(dbPath);

        CHECK(analyzer.isOpen());

        GitSkillsDatabaseParser parser(dbPath);

        vector<string> repos =
            parser.getMultiSkillRepositories(1);

        if (!repos.empty())
        {
            vector<NearMatchReuseResult> results =
                analyzer.analyzeRepositoryReuse(repos[0]);

            for (const auto& result : results)
            {
                CHECK(result.reuseCount > 0);
                CHECK(result.averageSimilarity >= 0.80);
                CHECK(result.averageSimilarity <= 0.999);
                CHECK(result.survivalRate >= 0.0);
                CHECK(result.survivalRate <= 1.0);

                cout << "Repository: "
                     << result.repoFullName << endl;

                cout << "Primary skill: "
                     << result.primaryPath << endl;

                cout << "Reuse count: "
                     << result.reuseCount << endl;

                cout << "Average similarity: "
                     << result.averageSimilarity << endl;

                cout << "Survival rate: "
                     << result.survivalRate << endl;

                cout << "Lifespan (days): "
                     << result.lifespanDays << endl;

                cout << "Total commits: "
                     << result.totalCommits << endl;
            }
        }

    }

    // Test 11: Analyze all repositories
    void ReuseTest::testAnalyzeAllRepositories()
    {
        TestReport::startTest("Analyze All Repositories");

        SkillReuseAnalyzer analyzer(dbPath);

        CHECK(analyzer.isOpen());

        vector<NearMatchReuseResult> results =
            analyzer.analyzeAllRepositories(5);

        for (const auto& result : results)
        {
            cout << "Repository: "
                 << result.repoFullName << endl;

            cout << "Reuse count: "
                 << result.reuseCount << endl;
        }

        cout << "Total reuse groups: "
             << results.size() << endl;

    }

    // Test 12: Analysis options
    void ReuseTest::testAnalysisOptions()
    {
        TestReport::startTest("Analysis Options");

        AnalysisOptions options;

        options.minSimilarityThreshold = 0.85;
        options.maxSimilarityThreshold = 0.99;
        options.minContentLength = 100;
        options.ignoreFrontmatter = false;

        SkillReuseAnalyzer analyzer(dbPath, options);

        CHECK(analyzer.isOpen());

    }

    // Run all tests
    void ReuseTest::runAllTests()
    {
        TestReport::startSuite("Skill Reuse");

        // These tests only need text, so they always run.
        testSimilarityIdenticalText();
        testSimilarityDifferentText();
        testSimilarityNearMatch();
        testFrontmatterRemoval();
        testSurvivalRate();

        // These need the GitSkills sample database in the folder the program runs from.
        if (!std::ifstream(dbPath).good()) {
            const std::string reason = dbPath + " not found";
            for (const char* name : {"Database Connection", "Artifact Count", "Skills By Repository",
                                    "Multi-Skill Repositories", "Repository Reuse Analysis",
                                    "Analyze All Repositories", "Analysis Options"}) {
                TestReport::skipTest(name, reason);
            }
            return;
        }
        testDatabaseConnection();
        testArtifactCount();
        testGetSkillsByRepository();
        testMultiSkillRepositories();
        testAnalyzeRepositoryReuse();
        testAnalyzeAllRepositories();
        testAnalysisOptions();

    }
