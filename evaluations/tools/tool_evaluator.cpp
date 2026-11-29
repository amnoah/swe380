
//
// Created by maxba on 11/29/2026.
//

#include "tool_evaluator.h"
#include <algorithm>
#include <cctype>
#include <vector>

ToolMetrics SkillToolEvaluator::evaluate(const std::string& rawMarkdown) {
    ToolMetrics metrics;

    // Dictionary of common tools and programming languages
    const std::vector<std::string> tools = {
        // Programming languages
        "python", "c++", "c#", "java", "javascript",
        "typescript", "rust", "ruby", "php", "swift",
        "kotlin", "golang", "scala", "bash", "powershell",
        "html", "css", "sql",

        // Version control
        "git", "github", "gitlab", "bitbucket", "svn",

        // Frameworks and libraries
        "react", "angular", "vue", "django", "flask",
        "node.js", "express.js", "next.js", "spring boot",
        "jquery", "tensorflow", "pytorch", "numpy", "pandas",

        // Databases
        "sqlite", "mysql", "postgresql", "mongodb",
        "redis", "mariadb", "elasticsearch",

        // Build tools and package managers
        "cmake", "maven", "gradle", "webpack", "vite",
        "npm", "pip", "pnpm", "yarn", "cargo", "nuget",

        // Testing tools
        "pytest", "jest", "junit", "selenium",
        "playwright", "googletest", "vitest",

        // Deployment and cloud tools
        "docker", "kubernetes", "terraform", "jenkins",
        "ansible", "aws", "azure", "google cloud",

        // Development environments
        "vscode", "vs code", "visual studio", "clion",
        "intellij", "pycharm", "eclipse", "vim", "neovim",

        // AI tools
        "chatgpt", "claude", "codex", "github copilot",
        "ollama", "langchain",

        // Other development tools
        "curl", "wget", "postman", "swagger",
        "nginx", "linux", "ubuntu", "ffmpeg"
    };

    // Convert the skill content to lowercase
    std::string content = rawMarkdown;

    std::transform(content.begin(), content.end(),
                   content.begin(), [](unsigned char c) {
        return std::tolower(c);
    });

    // Check whether a character belongs to a word
    auto isWordCharacter = [](unsigned char c) {
        return std::isalnum(c) || c == '_' ||
               c == '+' || c == '#';
    };

    // Count occurrences of each tool
    for (const std::string& tool : tools) {
        size_t position = 0;
        int count = 0;

        while ((position = content.find(tool, position))
               != std::string::npos) {

            size_t end = position + tool.length();

            bool validStart = position == 0 ||
                !isWordCharacter(content[position - 1]);

            bool validEnd = end == content.length() ||
                !isWordCharacter(content[end]);

            if (validStart && validEnd) {
                count++;
            }

            position = end;
        }

        // Store tools that were found
        if (count > 0) {
            metrics.toolCounts[tool] = count;
            metrics.totalReferences += count;
            metrics.uniqueTools++;
        }
    }

    return metrics;
}
