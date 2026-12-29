#include "pchCore.h"
#include "utils.h"
#include <fribidi/fribidi.h>



std::string Utils::to_display_sring(const std::string& utf8)
{
	if (utf8.empty()) return utf8;

	std::vector<FriBidiChar> str(utf8.size() + 1);
	FriBidiStrIndex len = fribidi_charset_to_unicode(
		FRIBIDI_CHAR_SET_UTF8, utf8.c_str(), (FriBidiStrIndex)utf8.size(), str.data());

	std::vector<FriBidiCharType>    types(len);
	std::vector<FriBidiBracketType> brackets(len);
	std::vector<FriBidiLevel>       levels(len);
	std::vector<FriBidiArabicProp>  props(len);

	fribidi_get_bidi_types(str.data(), len, types.data());
	fribidi_get_bracket_types(str.data(), len, types.data(), brackets.data());

	FriBidiParType base = FRIBIDI_PAR_ON;   // auto-detect direction
	fribidi_get_par_embedding_levels_ex(types.data(), brackets.data(), len, &base, levels.data());

	fribidi_get_joining_types(str.data(), len, props.data());
	fribidi_join_arabic(types.data(), len, levels.data(), props.data());

	const FriBidiFlags flags = FRIBIDI_FLAGS_DEFAULT | FRIBIDI_FLAGS_ARABIC;
	fribidi_shape(flags, levels.data(), len, props.data(), str.data());
	fribidi_reorder_line(flags, types.data(), len, 0, base, levels.data(), str.data(), nullptr);

	std::string out(len * 4 + 1, '\0');
	int n = fribidi_unicode_to_charset(FRIBIDI_CHAR_SET_UTF8, str.data(), len, out.data());
	out.resize(n);
	return out;
}

bool Utils::is_subpath(const fs::path& child, const fs::path& parent)
{
	std::error_code ec;

	auto childPath = fs::weakly_canonical(child, ec);
	if (ec) return false;

	auto parentPath = fs::weakly_canonical(parent, ec);
	if (ec) return false;

	auto [parentIt, childIt] = std::mismatch(parentPath.begin(), parentPath.end(), childPath.begin(), childPath.end());

	return parentIt == parentPath.end();
}

std::string Utils::to_lower(std::string str)
{
	{
		for (char& x : str)
		{
			x = std::tolower(x);
		}
		return str;
	}
}

std::wstring Utils::to_lowerW(std::wstring s)
{
	if (!s.empty())
		CharLowerBuffW(s.data(), (DWORD)s.size());
	return s;
}

std::string Utils::reform_string(const std::string& str, const int& count)
{
	if (count > str.size()) return str;
	if (count < 0) return str;

	std::string res = str.substr(0, count);

	for (size_t i = 0; i < 3; ++i)
	{
		res += '.';
	}
	return res;
}

const std::string Utils::file_type_to_string(const fs::file_type& type)
{
	switch (type)
	{
	case fs::file_type::directory:
	{
		return "File Folder";
		break;
	}
	case fs::file_type::regular:
	{
		return "Regular File";
		break;
	}
	case fs::file_type::symlink:
	{
		return "Symbolic Link";
		break;
	}
	case fs::file_type::block:
	{
		return "Block";
		break;
	}
	case fs::file_type::fifo:
	{
		return "Fifo";
		break;
	}
	case fs::file_type::character:
	{
		return "Character";
		break;
	}
	case fs::file_type::not_found:
	{
		return "Not Found";
		break;
	}
	case fs::file_type::unknown:
	{
		return "Unknown File";
		break;
	}
	default:
		return "Default";
		break;
	}
}