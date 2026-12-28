#include "pchCore.h"
#include "fileOperations.h"
#include "SHA256.h"

namespace FileOperations
{
	namespace
	{
		struct Guard
		{
			std::atomic<bool>& m_finished;

			Guard(std::atomic<bool>& finished)
				: m_finished(finished)
			{
			}

			~Guard()
			{
				m_finished = true;
			}
		};
	}
}

CopyReturn FileOperations::copy_paste_helper(const fs::path& source, const fs::path& destination, std::atomic<double>& Sizeprogress, std::atomic<int>& filesCountProgress, std::atomic<bool>& cancel_request)
{
	if (!fs::exists(source))
	{
		std::string e = std::format("Source path [{}] does not exist.", Utils::to_display_sring(Utils::path_to_utf8(source)));
		return CopyReturn(std::nullopt, e);
	}
	std::error_code ec;

	std::string name_of_the_folder;
	fs::path dest;
	// If the copied directory is a folder 
	if (fs::is_directory(source))
	{
		if (Utils::is_subpath(destination, source))
		{
			std::string e = std::format("Cannot copy [{}] \ninto its own subfolder [{}].",
				Utils::to_display_sring(Utils::path_to_utf8(source)),
				Utils::to_display_sring(Utils::path_to_utf8(destination)));
			return CopyReturn(std::nullopt, e);
		}

		auto u8_str1 = source.filename().u8string();
		std::string utf8_path1(u8_str1.begin(), u8_str1.end());

		name_of_the_folder = FileUtils::generate_new_folder_name(destination, utf8_path1, NewType::FOLDER);
		dest = destination / Utils::utf8_to_path(name_of_the_folder);
		std::error_code ec_longPath;

		fs::create_directories(dest, ec_longPath);

		if (ec_longPath)
		{
			std::string e = std::format("Failed to create target directory [{}]: {}", Utils::to_display_sring(Utils::path_to_utf8(dest)), ec_longPath.message());
			return CopyReturn(std::nullopt, e);
		}

		for (auto entry = fs::recursive_directory_iterator(source, fs::directory_options::skip_permission_denied, ec); entry != fs::recursive_directory_iterator(); entry.increment(ec))
		{
			if (cancel_request)
			{
				return CopyReturn(dest, std::nullopt);
			}
			fs::path relativePath = fs::relative(entry->path(), source);
			fs::path targetPath = dest / relativePath;

			if (entry->is_directory())
			{
				std::error_code ec_longPath;
				fs::create_directories(targetPath, ec_longPath);
				if (ec_longPath)
				{
					std::string e = std::format("Failed to create target directory [{}]: {}", Utils::to_display_sring(Utils::path_to_utf8(targetPath)), ec_longPath.message());
				}
			}

			else if (entry->is_regular_file())
			{
				copy_in_chuncks(entry->path(), targetPath, Sizeprogress, filesCountProgress, cancel_request);
				if (cancel_request) return CopyReturn(dest, std::nullopt);

			}

			if (ec)
			{
				continue;
			}
		}
	}

	// If the copied directory is a regular file so it does not need the access to the for loop
	else if (fs::is_regular_file(source))
	{
		auto u8_str1 = source.filename().u8string();
		std::string utf8_path1(u8_str1.begin(), u8_str1.end());

		name_of_the_folder = FileUtils::generate_new_folder_name(destination, utf8_path1, NewType::REG_FILE);
		dest = destination / Utils::utf8_to_path(name_of_the_folder);

		copy_in_chuncks(source, dest, Sizeprogress, filesCountProgress, cancel_request);
	}

	if (ec)
	{
		return CopyReturn(dest, std::format("Copy completed with errors: {}", ec.message()));
	}

	return CopyReturn(dest, std::nullopt);
}

void FileOperations::copy_in_chuncks(const fs::path& source, const fs::path& destination, std::atomic<double>& Sizeprogress, std::atomic<int>& filesCountProgress, std::atomic<bool>& cancel_request)
{
	constexpr int BufferSize = 1024 * 1024; // 1 MB

	std::ifstream readFrom(source, std::ios::binary);

	if (!readFrom.is_open()) return;

	std::ofstream destionationFile(destination, std::ios::binary);

	if (!destionationFile.is_open()) return;

	std::vector<char> buffer(BufferSize);

	while (readFrom)
	{
		if (cancel_request)
		{
			readFrom.close();
			destionationFile.close();
			std::filesystem::remove(destination);
			return;
		}

		readFrom.read(buffer.data(), BufferSize);

		std::streamsize bytes = readFrom.gcount();

		if (bytes > 0)
		{
			destionationFile.write(buffer.data(), bytes);

			Sizeprogress += bytes;

			if (!destionationFile) return;
		}

	}
	filesCountProgress++;
}

const CopyReturn FileOperations::copy_paste(const fs::path& source, const fs::path& destination, std::atomic<double>& Sizeprogress, std::atomic<int>& filesCountProgress, std::atomic<bool>& cancel_request)
{
	return copy_paste_helper(source, destination, Sizeprogress, filesCountProgress, cancel_request);
}

const CopyReturn FileOperations::cut_paste(const fs::path& source, const fs::path& destination, std::atomic<double>& Sizeprogress, std::atomic<int>& filesCountProgress, std::atomic<bool>& cancel_request)
{
	if (!fs::exists(source)) {
		std::string e = std::format("Source path [{}] does not exist.", Utils::to_display_sring(Utils::path_to_utf8(source)));
		return CopyReturn(std::nullopt, e);
	}

	std::error_code ec;

	auto u8_filename = source.filename().u8string();
	std::string utf8_name(u8_filename.begin(), u8_filename.end());
	NewType type = fs::is_directory(source) ? NewType::FOLDER : NewType::REG_FILE;

	std::string new_name = FileUtils::generate_new_folder_name(destination, utf8_name, type);
	fs::path target_dest = destination / Utils::utf8_to_path(new_name);

	// 2. Fast Path: Try atomic OS rename (same partition/drive)
	fs::rename(source, target_dest, ec);

	if (!ec) {
		// Fast path succeeded!
		return CopyReturn(target_dest, std::nullopt);
	}

	// 3. Fallback: Cross-drive move (Copy + Delete)
	// IMPORTANT: Bypass Guard in copy_paste to avoid double-guard issues
	CopyReturn copy_res = copy_paste_helper(source, target_dest, Sizeprogress, filesCountProgress, cancel_request);

	// If canceled by user, do NOT delete source!
	if (cancel_request) {
		return copy_res;
	}

	// If copy succeeded without errors, remove the source
	if (copy_res.finalPath.has_value() && !copy_res.msg.has_value()) {
		std::error_code remove_ec;
		fs::remove_all(source, remove_ec);

		if (remove_ec) {
			return CopyReturn(copy_res.finalPath, std::format("Failed to remove source after copying: {}", remove_ec.message()));
		}
	}

	return copy_res;
}

void FileOperations::permanent_delete(const fs::path& path_to_delete)
{
	if (!fs::exists(path_to_delete))
	{
		std::cerr << "Error: source path doesnot exist.....! " << std::endl;
		return;
	}
	std::error_code ec;

	int deleted_files = fs::remove_all(path_to_delete, ec);
	if (ec)
	{
		std::cerr << "Failed to wipe directory: " << ec.message() << '\n';
	}
#ifdef _DEBUG
	std::cout << "Number of files deleted: " << deleted_files << std::endl;
#endif
	return;
}

void FileOperations::recycleBin_delete(const fs::path& path_to_delete)
{
	if (!fs::exists(path_to_delete))
	{
		std::cerr << "Error: source path doesnot exist.....! " << std::endl;
		return;
	}
	// Initialize COM library for the current thread
	HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
	if (FAILED(hr))
	{
		std::cerr << "Failed to initialize COM library. HRESULT: " << hr << std::endl;
		return;
	}

	IFileOperation* pfo = nullptr;
	bool success = false;

	// Create instance of IFileOperation
	hr = CoCreateInstance(CLSID_FileOperation, NULL, CLSCTX_ALL, IID_PPV_ARGS(&pfo));
	if (SUCCEEDED(hr))
	{
		hr = pfo->SetOperationFlags(FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_NOERRORUI);

		if (SUCCEEDED(hr))
		{
			IShellItem* psiTarget = nullptr;
			// Create a Shell Item from the absolute path string
			std::wstring wPath = path_to_delete.wstring();
			hr = SHCreateItemFromParsingName(wPath.c_str(), NULL, IID_PPV_ARGS(&psiTarget));

			if (SUCCEEDED(hr))
			{
				// Queue the item for deletion
				hr = pfo->DeleteItem(psiTarget, nullptr);
				psiTarget->Release();

				if (SUCCEEDED(hr))
				{
					// Execute the actual move to Recycle Bin
					hr = pfo->PerformOperations();
					if (SUCCEEDED(hr))
					{
						success = true;
					}
				}
			}
		}
		pfo->Release();
	}

	// Clean up COM initialization
	CoUninitialize();

	// Error reporting matching your design
	if (!success)
	{
		std::cerr << "Failed to wipe directory using IFileOperation. HRESULT: " << hr << '\n';
	}

#ifdef _DEBUG
	if (success)
	{
		std::cout << "Directory successfully sent to Recycle Bin." << std::endl;
	}
#endif
	return;
}

const fs::path FileOperations::create_folder(fs::path& to_create, const std::string& name, const NewType& type)
{
	std::error_code ec;
	if (!fs::exists(to_create, ec) || ec)
	{
		return "";
	}
	if (type == NewType::FOLDER)
	{
		std::error_code ec;
		fs::path newFolder = to_create / name;
		if (fs::create_directory(newFolder, ec)) return newFolder;
		if (ec)
		{
			std::cerr << "Error when creating " << name << std::endl;
			return "";
		}
	}
	else
	{
		fs::path newFilePath = to_create / name;
		switch (type)
		{
		case NewType::RAR:
		{
			bool success = fs::copy_file("assets/templates/temp.rar", newFilePath);
			if (!success) return "";
			return newFilePath;
			break;
		}
		case NewType::ZIP:
		{
			bool success = fs::copy_file("assets/templates/temp.zip", newFilePath);
			if (!success) return "";
			return newFilePath;
			break;
		}
		case NewType::EXCEL:
		{
			bool success = fs::copy_file("assets/templates/temp.xlsx", newFilePath);
			if (!success) return "";
			return newFilePath;
			break;
		}
		case NewType::ACCESS_DATABASE:
		{
			bool success = fs::copy_file("assets/templates/temp.accdb", newFilePath);
			if (!success) return "";
			return newFilePath;
			break;
		}
		case NewType::PUBLISHER_DOCUMENT:
		{
			bool success = fs::copy_file("assets/templates/temp.pub", newFilePath);
			if (!success) return "";
			return newFilePath;
			break;
		}
		default:
		{
			std::ofstream newfile(newFilePath);
			return newFilePath;
			break;
		}
		}
	}

	return "";
}

RenameReturn FileOperations::rename_file(fs::path& to_rename, fs::path new_name)
{
	if (new_name.empty()) return RenameReturn(std::nullopt, false, "New name cannot be empty.");

	std::error_code ec;

	if (fs::is_regular_file(to_rename, ec))
	{
		if (new_name.has_extension())
		{
			if (new_name.extension() != to_rename.extension()) return RenameReturn(std::nullopt, false, "File extension cannot be changed during rename.");
		}
		else
		{
			new_name.replace_extension(to_rename.extension());
		}
	}

	const fs::path parent = to_rename.parent_path();
	const fs::path target = parent / new_name;

	// Renaming to the exact same path is a no-op (also avoids creating "name (1)")
	if (target == to_rename) return RenameReturn(std::nullopt, false, "New name is the same as the current name.");

	if (fs::is_directory(target, ec))
	{
		new_name = Utils::utf8_to_path(FileUtils::generate_new_folder_name(
			parent, Utils::path_to_utf8(new_name.filename()), NewType::FOLDER));
	}
	else if (fs::is_regular_file(target, ec))
	{
		new_name = Utils::utf8_to_path(FileUtils::generate_new_folder_name(
			parent, Utils::path_to_utf8(new_name.filename()), NewType::REG_FILE));
	}

	fs::path newPath = parent / new_name;

	fs::rename(to_rename, newPath, ec);
	if (ec)
	{
		if (ec == std::errc::permission_denied ||
			ec == std::errc::device_or_resource_busy ||
			ec.value() == 5 /* ERROR_ACCESS_DENIED */ ||
			ec.value() == 32 /* ERROR_SHARING_VIOLATION */)
		{
			const std::string error = "The folder is currently being used by another program";
			return RenameReturn(std::nullopt, false, error);
		}
		const std::string error = "Failed to rename file: " + ec.message();
		return RenameReturn(std::nullopt, false, error);
	}
	return RenameReturn(newPath, true, std::nullopt);
}

void FileOperations::find_empty_folders(const fs::path& source, std::vector<EmptyFolder>& empty_folders, std::atomic<bool>& cancel_request)
{
	if (!empty_folders.empty()) empty_folders.clear();
	std::error_code ec;
	if (!fs::is_directory(source, ec)) return;

	if (fs::is_empty(source, ec) && !ec)
	{
		empty_folders.emplace_back(EmptyFolder(source));
		return;
	}

	for (fs::recursive_directory_iterator it(
		source,
		fs::directory_options::skip_permission_denied,
		ec);
		it != fs::recursive_directory_iterator();
		it.increment(ec))
	{
		if (cancel_request)
			break;

		const auto& entry = *it;

		if (entry.is_directory(ec) && !ec)
		{
			DWORD attributes = GetFileAttributesW(entry.path().c_str());

			if (attributes != INVALID_FILE_ATTRIBUTES)
			{
				if (attributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM))
				{
					it.disable_recursion_pending();
					continue;
				}
			}

			if (fs::is_empty(entry.path(), ec) && !ec)
			{
				empty_folders.emplace_back(EmptyFolder(entry.path()));
			}
		}
	}
	return;
}

// Duplicates APIs
void FileOperations::find_duplicates(std::vector<Duplicate>& duplicates, const fs::path target, std::atomic<bool>& cancel_request)
{
	if (cancel_request)
	{
		return;
	}
	std::error_code ec;

	std::vector<fs::directory_entry> candidets;

	// putting the files in the candidtes vector [First Round]
	for (const auto& entry : fs::recursive_directory_iterator(target, fs::directory_options::skip_permission_denied, ec))
	{
		if (cancel_request)
		{
			return;
		}
		if (ec)
		{
			std::cerr << "find_duplicates() Error 1st call for ec...." << std::endl;
			continue;
		}

		if (entry.is_regular_file(ec))
		{
			if (ec)
			{
				std::cerr << "find_duplicates() Error 2nd call for ec...." << std::endl;
				continue;
			}
			candidets.emplace_back(entry);
		}

	}

	// [First Filter] Comparing the sizes of the files and remove the ones that has no similer size [Second Round]
	if (cancel_request)
	{
		return;
	}
	std::sort(candidets.begin(), candidets.end(), [](const fs::directory_entry& a, const fs::directory_entry& b)
		{
			return a.file_size() < b.file_size();
		});
	int count = 0;
	int iterator = 0;
	for (size_t i = 0; i < candidets.size(); ++i)
	{
		if (cancel_request)
		{
			return;
		}
		if (i + 1 >= candidets.size())
		{
			if (count == 0)
			{
				continue;
			}
			else if (count != 0)
			{
				candidets[iterator] = candidets[i];
				iterator++;
				count = 0;
			}
			break;
		}
		if (candidets[i].file_size() == candidets[i + 1].file_size())
		{
			candidets[iterator] = candidets[i];
			count++;
			iterator++;
		}
		else
		{
			if (count == 0)
			{
				continue;
			}
			else if (count != 0)
			{
				candidets[iterator] = candidets[i];
				iterator++;
				count = 0;
			}
		}
	}

	// [Second Filter] Compating the first 64 Bytes [Third Round]
	std::unordered_map<std::string, std::vector<fs::directory_entry>> groups;

	for (size_t i = 0; i < iterator; i++)
	{
		if (cancel_request)
		{
			return;
		}
		std::ifstream read(candidets[i].path(), std::ios::binary);
		if (!read)
		{
			continue;
		}
		std::array<uint8_t, 64> buffer;

		read.read(reinterpret_cast<char*>(buffer.data()), 64);
		std::streamsize bytesCount = read.gcount();

		HashForge::SHA256 Hasher;
		Hasher.Update(std::span<const uint8_t>(
			buffer.data(),
			static_cast<size_t>(bytesCount)
		));
		groups[Hasher.Finalize()].emplace_back(candidets[i]);
		read.close();
	}
	iterator = 0;
	for (const auto& [key, value] : groups)
	{
		if (cancel_request)
		{
			return;
		}
		if (value.size() < 2)
		{
			continue;
		}
		for (const auto& entry : value)
		{
			candidets[iterator] = entry;
			iterator++;
		}
	}

	// [Third Filter] Hashing each remaining file form the last 2 filters and compare the hashes
	std::unordered_map<std::string, std::vector<fs::directory_entry>> groups2;
	for (size_t i = 0; i < iterator; i++)
	{
		if (cancel_request)
		{
			return;
		}
		HashForge::SHA256 Hasher;
		groups2[Hasher.HashFile(candidets[i], cancel_request)].emplace_back(candidets[i]);
	}

	int groupIdTemp = 0;
	for (const auto& [key, value] : groups2)
	{
		if (cancel_request)
		{
			return;
		}
		if (value.size() < 2)
		{
			continue;
		}

		for (const fs::directory_entry& entry : value)
		{
			duplicates.emplace_back(Duplicate(entry.path(), entry.file_size(), groupIdTemp));
		}
		groupIdTemp++;
	}
	return;
}

// Find Largerst files 
void FileOperations::find_largest_files(std::vector<LargestFile>& largest_files, const fs::path& target, std::atomic<bool>& cancel_request, const double& MaxSize)
{
	if (!largest_files.empty()) largest_files.clear();
	std::error_code ec;

	for (fs::recursive_directory_iterator it(target, fs::directory_options::skip_permission_denied, ec), end; it != end && !ec; it.increment(ec))
	{
		if (cancel_request)
		{
			return;
		}
		const auto& entry = *it;
		std::error_code entry_ec;
		if (entry.is_regular_file(entry_ec) && !entry_ec)
		{
			auto size = entry.file_size(entry_ec);
			if (!entry_ec && size >= MaxSize * 1024 * 1024)
			{
				largest_files.emplace_back(LargestFile(entry.path(), size));

				LargestFile key = largest_files.back();
				int j = largest_files.size() - 1;


				while (j > 0 && key.size > largest_files[j - 1].size)
				{
					largest_files[j] = largest_files[j - 1];
					j--;
				}
				largest_files[j] = key;
			}
		}
	}
	return;
}

std::vector<fs::path> FileOperations::get_files_from_path(const fs::path& path, bool recuirsive)
{
	std::vector<fs::path> res;

	std::error_code ec;
	if (recuirsive)
	{
		for (const auto& entry : fs::directory_iterator(path, ec))
		{
			if (ec) continue;

			AccessResult check = FileUtils::check_access(entry.path());
			if (check == AccessResult::ACCESS_DENIED || check == AccessResult::LOCKED_OR_IN_USE)
			{
				continue;
			}
			if (entry.is_directory()) continue;

			res.emplace_back(entry.path());
		}
	}
	else
	{
		for (const auto& entry : fs::recursive_directory_iterator(path, ec))
		{
			if (ec) continue;

			AccessResult check = FileUtils::check_access(entry.path());
			if (check == AccessResult::ACCESS_DENIED || check == AccessResult::LOCKED_OR_IN_USE)
			{
				continue;
			}
			if (entry.is_directory()) continue;

			res.emplace_back(entry.path());
		}
	}
	return res;
}

void FileOperations::get_extentions_from_path(const fs::path& path, std::vector<ExtentionSelected>& res, bool recursive, std::atomic<bool>& cancelRequest)
{
	std::unordered_set<std::string> visited;

	std::error_code ec;

	fs::recursive_directory_iterator it(path, fs::directory_options::skip_permission_denied, ec);

	fs::recursive_directory_iterator end;

	while (it != end)
	{
		if (cancelRequest) return;
		const auto& entry = *it;

		if (!recursive && entry.is_directory(ec))
		{
			it.disable_recursion_pending();
		}

		ec.clear();

		if (!entry.is_directory(ec) && !ec)
		{
			std::string extension = entry.path().extension().string();

			if (!extension.empty() && visited.insert(extension).second)
			{
				res.push_back({ extension, false });
			}
		}

		ec.clear();
		it.increment(ec);
		ec.clear();
	}
}
