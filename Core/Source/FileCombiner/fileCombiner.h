#pragma once 

namespace fs = std::filesystem;

class FileCombiner 
{
public:
	static inline void Combine(const fs::path& outPath, const fs::path& inputPath, const std::unordered_set<std::string>& includes, const std::unordered_set<fs::path>& execludeDirectories);
};