#include "pchCore.h"

#include "fileCombiner.h"

inline void FileCombiner::Combine(const fs::path& outPath, const fs::path& inputPath, const std::unordered_set<std::string>& includes, const std::unordered_set<fs::path>& execludeDirectories)
{
    if (!fs::exists(inputPath) || !fs::is_directory(inputPath))
    {
        std::cerr << "Invalid input directory.\n";
        return;
    }

    std::vector<fs::path> files;

    fs::path absoluteOutput = fs::absolute(outPath).lexically_normal();

    // Collect all relevant files.
    for (auto it = fs::recursive_directory_iterator(inputPath, fs::directory_options::skip_permission_denied); it != fs::recursive_directory_iterator(); ++it)
    {
        if (it->is_directory() && execludeDirectories.find(it->path()) != execludeDirectories.end())
        {
            it.disable_recursion_pending();
        }
        if (!it->is_regular_file()) continue;

        // Check if it the same output file 
        if (fs::absolute(it->path()).lexically_normal() == absoluteOutput) continue;

        if (includes.find(it->path().extension().string()) != includes.end()) files.push_back(it->path());
    }

    // Keep the output deterministic.
    std::sort(files.begin(), files.end());

    // Create output directory if necessary.
    if (!outPath.parent_path().empty()) fs::create_directories(outPath.parent_path());

    // Overwrite previous output.
    std::ofstream outFile(outPath, std::ios::binary | std::ios::trunc);

    if (!outFile.is_open())
    {
        std::cerr << "Could not open output file.\n";
        return;
    }

    for (const auto& filePath : files)
    {
        std::ifstream inFile(filePath, std::ios::binary);

        if (!inFile.is_open())
        {
            std::cerr << "Failed to read: " << filePath.string() << '\n';
            continue;
        }

        // Preserve the relative directory structure.
        fs::path relativePath = fs::relative(filePath, inputPath);

        outFile
            << "\n========================================\n"
            << "FILE: " << relativePath.generic_string() << '\n'
            << "========================================\n\n";

        outFile << inFile.rdbuf();

        outFile << "\n\n";

        inFile.close();
    }

    outFile.close();

    std::cout << "Files combined successfully!\n";
    std::cout << "Total files: " << files.size() << '\n';
    std::cout << "Output: " << outPath.string() << '\n';
}
