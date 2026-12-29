#pragma once 

namespace fs = std::filesystem;

namespace Utils
{
	std::string to_lower(std::string str);

	std::wstring to_lowerW(std::wstring s);

	std::string reform_string(const std::string& str, const int& count);

	const std::string file_type_to_string(const fs::file_type& type);

	inline fs::path utf8_to_path(const std::string& s)
	{
		return fs::path(std::u8string(s.begin(), s.end()));
	}

	inline std::string path_to_utf8(const fs::path& p)
	{
		auto s = p.u8string();
		return std::string(s.begin(), s.end());
	}

	std::string to_display_sring(const std::string& utf8);

	bool is_subpath(const fs::path& child, const fs::path& parent);
};