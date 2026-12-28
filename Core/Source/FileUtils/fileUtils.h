#pragma once
#include "Types/types.h"

namespace FileUtils
{
	std::string generate_new_folder_name(const fs::path& path, const std::string& name, const NewType& type);

	std::string form_breadcrumb_navigation_string(const fs::path& path_to_format);

	AccessResult check_access(const fs::path& path);

	EntryDataReturn get_total_files_size(const fs::path& path);

	const std::string get_last_modified_since(const fs::path& path);

	const fileSize decide_file_size_format(const double& count_in_bytes);
};