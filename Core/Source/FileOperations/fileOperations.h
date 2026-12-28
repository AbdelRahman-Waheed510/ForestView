#pragma once 
#include "Types/types.h"
#include "Utils/utils.h"
#include "FileUtils/fileUtils.h"

namespace FileOperations
{
	CopyReturn copy_paste_helper(const fs::path& source, const fs::path& destination, std::atomic<double>& Sizeprogress, std::atomic<int>& filesCountProgress, std::atomic<bool>& cancel_request);

	void copy_in_chuncks(const fs::path& source, const fs::path& destination, std::atomic<double>& Sizeprogress, std::atomic<int>& filesCountProgress, std::atomic<bool>& cancel_request);
	
	const CopyReturn copy_paste(const fs::path& source, const fs::path& destination, std::atomic<double>& Sizeprogress, std::atomic<int>& filesCountProgress, std::atomic<bool>& cancel_request);

	const CopyReturn cut_paste(const fs::path& source, const fs::path& destination, std::atomic<double>& Sizeprogress, std::atomic<int>& filesCountProgress, std::atomic<bool>& cancel_request);

	void permanent_delete(const fs::path& path_to_delete);

	void recycleBin_delete(const fs::path& path_to_delete);

	const fs::path create_folder(fs::path& to_create, const std::string& name, const NewType& type);

	RenameReturn rename_file(fs::path& to_rename, fs::path new_name);

	void find_empty_folders(const fs::path& source, std::vector<EmptyFolder>& empty_folders, std::atomic<bool>& cancel_request);

	// Duplicates APIs
	void find_duplicates(std::vector<Duplicate>& duplicates, const fs::path target, std::atomic<bool>& cancel_request);

	// Find Largerst files 
	void find_largest_files(std::vector<LargestFile>& largest_files, const fs::path& target, std::atomic<bool>& cancel_request, const double& MaxSize = 10.0);

	std::vector<fs::path> get_files_from_path(const fs::path& path, bool recuirsive);

	void get_extentions_from_path(const fs::path& path, std::vector<ExtentionSelected>& res, bool recursive, std::atomic<bool>& cancelRequest);

};