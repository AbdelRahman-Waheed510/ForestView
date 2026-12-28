#include "pchCore.h"
#include "fileUtils.h"
#include "Utils/utils.h"

std::string FileUtils::generate_new_folder_name(const fs::path& dir, const std::string& name, const NewType& type)
{
	std::error_code ec;
	if (!fs::exists(dir / Utils::utf8_to_path(name), ec)) return name;

	std::string stem = name;
	std::string ext;

	if (type == NewType::REG_FILE)
	{
		const fs::path namePath = Utils::utf8_to_path(name);
		stem = Utils::path_to_utf8(namePath.stem());
		ext = Utils::path_to_utf8(namePath.extension());
	}

	for (int count = 1;; ++count)
	{
		std::string candidate = std::format("{} ({}){}", stem, count, ext);
		if (!fs::exists(dir / Utils::utf8_to_path(candidate), ec))
			return candidate;
	}
}

std::string FileUtils::form_breadcrumb_navigation_string(const fs::path& path_to_format) {
	const int LIMIT = 100;
	std::string result = "";

	for (const auto& part : path_to_format)
	{
		if (result.empty())
		{
			auto u8_str = part.u8string();
			std::string utf8_path(u8_str.begin(), u8_str.end());

			result += Utils::to_display_sring(utf8_path);
			continue;
		}
		auto u8_str = part.u8string();
		std::string utf8_path(u8_str.begin(), u8_str.end());

		result += Utils::to_display_sring(utf8_path);
		result += " > ";
	}
	if ((int)result.size() > LIMIT)
	{
		int max = (int)result.size() - LIMIT;
		int index_pos = 0;
		for (size_t i = max - 1; i < (int)result.size(); ++i)
		{
			if (result[i] == '>')
			{
				index_pos = i + 2;
				break;
			}
		}
		result = "... > " + result.substr(index_pos, (int)result.size());
	}
	return result;
}

AccessResult FileUtils::check_access(const fs::path& path)
{
	std::error_code ec;
	auto st = fs::status(path, ec);

	if (st.type() == fs::file_type::not_found)
		return AccessResult::NOT_FOUND;

	if (ec)
	{
		if (ec.value() == ERROR_ACCESS_DENIED || ec == std::errc::permission_denied)
			return AccessResult::ACCESS_DENIED;
		if (ec.value() == ERROR_NOT_READY)
			return AccessResult::NOT_READY;
		if (ec == std::errc::too_many_symbolic_link_levels)
			return AccessResult::SYMLINK_LOOP;
		return AccessResult::OTHER;
	}

	if (st.type() == fs::file_type::directory)
	{
		std::error_code dir_ec;
		fs::directory_iterator it(path, dir_ec);

		if (!dir_ec) return AccessResult::OK;

		if (dir_ec.value() == ERROR_ACCESS_DENIED || dir_ec == std::errc::permission_denied)
			return AccessResult::ACCESS_DENIED;
		if (dir_ec == std::errc::not_a_directory)
			return AccessResult::NOT_A_DIRECTORY;
		return AccessResult::OTHER;
	}

	std::ifstream file(path, std::ios::binary);
	if (!file.is_open())
	{
		if (errno == EACCES || ec == std::errc::permission_denied)
			return AccessResult::ACCESS_DENIED;
		return AccessResult::LOCKED_OR_IN_USE;
	}

	return AccessResult::OK;
}

EntryDataReturn FileUtils::get_total_files_size(const fs::path& path)
{
	EntryDataReturn data;

	std::error_code ec;
	if (fs::is_directory(path, ec))
	{
		for (const auto& entry : fs::recursive_directory_iterator(path, fs::directory_options::skip_permission_denied, ec))
		{
			std::error_code statEc;
			if (fs::is_regular_file(entry.status(statEc)) && !statEc)
			{
				std::error_code ec2;
				data.directorySize += entry.file_size(ec2);
				if (ec2)
				{
				}
				data.filesCount++;
			}
		}
		if (ec)
		{
			std::cerr << "Error while calulating the size" << std::endl;
			data.directorySize = 0.0;
			data.filesCount = 0;
			return data;
		}
	}
	else if (fs::is_regular_file(path, ec))
	{
		std::error_code sizeEc;
		auto sz = fs::file_size(path, sizeEc);
		if (!sizeEc) { data.directorySize += sz; data.filesCount++; }
		if (ec)
		{
			std::cerr << "Error while calulating the size" << std::endl;
			return data;
		}
	}

	return data;
}

const std::string FileUtils::get_last_modified_since(const fs::path& path)
{
	if (!fs::exists(path)) return "";

	fs::file_time_type time = fs::last_write_time(path);

	auto sys_time = std::chrono::clock_cast<std::chrono::system_clock>(time);

	auto local = std::chrono::zoned_time{ std::chrono::current_zone(), sys_time };

	std::string res = std::format("{:%Y-%m-%d %H:%M}", local);

	return res;

}

const fileSize FileUtils::decide_file_size_format(const double& count_in_bytes)
{
	if (count_in_bytes > (1024.0 * 1024.0 * 1024.0))
		return { count_in_bytes / (1024 * 1024 * 1024), "GB" };
	else if (count_in_bytes > (1024.0 * 1024.0))
		return { count_in_bytes / (1024.0 * 1024.0), "MB" };
	else if (count_in_bytes > 1024.0)
		return { count_in_bytes / (1024.0), "KB" };
	return { count_in_bytes, "Bytes" };
}