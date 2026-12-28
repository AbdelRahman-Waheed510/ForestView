#pragma once 
#include "tree.h"
#include "Texture.h"
#include "SHA256.h"
#include <fribidi/fribidi.h>
namespace fs = std::filesystem;
#include "Types/types.h"


class Explorer 
{
private:

	struct Guard 
	{
		std::atomic<bool>& m_finished;
		Guard(std::atomic<bool>& finished) : m_finished(finished)
		{
		}
		~Guard()
		{
			m_finished = true;
		}
	};
	uint32_t ID = 0;
	TexturesManager& M_texturesManager;	
	tree* t;
	std::vector<Entry> entries;
	std::stack<fs::path> redo_stack;
	std::stack<fs::path> undo_stack;
	
	FilterOptions filterBy = FilterOptions::ALL;

	SortType m_activeSortType = SortType::NAME;
	SortOrder m_activeSortOrder = SortOrder::ASCENDING;

private:

	void sort_entries();


public:
	
	Explorer(TexturesManager& textures_manager) : M_texturesManager(textures_manager)
	{
		load_partitions();
	}
	
	~Explorer() {};

	const std::stack<fs::path>& get_redo_stack() 
	{
		return redo_stack;
	}

	void set_redo_stack(const std::stack<fs::path>& redo_stack_to_set) 
	{
		redo_stack = redo_stack_to_set;
	}

	const std::stack<fs::path>& get_undo_stack()
	{
		return undo_stack;
	}

	void set_undo_stack(const std::stack<fs::path>& undo_stack_to_set)
	{
		undo_stack = undo_stack_to_set;
	}

	void load_partitions() 
	{
		if (!entries.empty()) entries.clear();
		wchar_t buffer[256];
		DWORD buffer_len = GetLogicalDriveStringsW(ARRAYSIZE(buffer), buffer);
		if (buffer_len > 0 && buffer_len < ARRAYSIZE(buffer)) {
			wchar_t* drive = buffer;
			while (*drive) {
				std::error_code ec;
				fs::directory_entry ent(fs::path(drive), ec);	
				if (ec)
				{
					std::cerr << "Error while loading partitions" << std::endl;
					drive += wcslen(drive) + 1;
					continue;
				}

				Entry e;
				e.entry = ent;
				e.textureId = M_texturesManager.decide_icon(ent);
				auto u8_str = (ent.path() == ent.path().root_path()) ? ent.path().u8string() : ent.path().filename().u8string();
				std::string utf8_path(u8_str.begin(), u8_str.end());
				e.name = utf8_path;
				entries.emplace_back(std::move(e));
				drive += wcslen(drive) + 1;
			}
		}
		return;
	}

	std::vector<fs::path> get_partitions() 
	{
		std::vector<fs::path> drives;
		wchar_t buffer[256];
		DWORD buffer_len = GetLogicalDriveStringsW(ARRAYSIZE(buffer), buffer);
		if (buffer_len > 0 && buffer_len < ARRAYSIZE(buffer)) {
			wchar_t* drive = buffer;
			while (*drive) {
				drives.push_back(fs::path(drive));
				drive += wcslen(drive) + 1;
			}
		}
		return drives;
	}
	
	int get_size() 
	{
		return entries.size();
	}

	void sort_entries(const SortType& type) 
	{
		if (type == m_activeSortType) 
		{
			if (m_activeSortOrder == SortOrder::ASCENDING) m_activeSortOrder = SortOrder::DESCENDING;
			else m_activeSortOrder = SortOrder::ASCENDING;
		}
		m_activeSortType = type;
		sort_entries();
	}

	void sort_entries(const SortOrder& orderType) 
	{
		if (orderType == m_activeSortOrder) return;
		m_activeSortOrder = orderType;
		sort_entries();
	}

	const SortType get_active_sort_tyoe() 
	{
		return m_activeSortType;
	}

	const SortOrder get_active_sort_order()
	{
		return m_activeSortOrder;
	}

	const fileSize decide_file_size_format(const double& count_in_bytes)
	{
		if (count_in_bytes > (1024.0 * 1024.0 * 1024.0))
			return { count_in_bytes / (1024 * 1024 * 1024), "GB" };
		else if (count_in_bytes > (1024.0 * 1024.0))
			return { count_in_bytes / (1024.0 * 1024.0), "MB" };
		else if (count_in_bytes > 1024.0)
			return { count_in_bytes / (1024.0), "KB" };
		return { count_in_bytes, "Bytes" };
	}


	void load_entries_from_specific_path(fs::path path)
	{
		if (!entries.empty())
		{
			entries.clear();
		}
		if (path.empty()) return;

		std::error_code ec;
		if (fs::is_regular_file(path, ec)) return;
		if (!fs::exists(path, ec)) return;

		for (const auto& entry : fs::directory_iterator(path, ec))
		{
			DWORD attr = GetFileAttributesW(entry.path().c_str());

			if (attr == INVALID_FILE_ATTRIBUTES)
				continue; // couldn't stat it, skip

			if (attr & (/*FILE_ATTRIBUTE_HIDDEN | */FILE_ATTRIBUTE_SYSTEM))
				continue; // skip hidden/system

			switch (filterBy)
			{
			case FilterOptions::FILES: 
			{
				if (entry.is_regular_file()) 
				{
					Entry entryToAdd = setup_entry(entry);
					entries.emplace_back(entryToAdd);
				}
				break;
			}
			case FilterOptions::FOLDERS:
			{
				if (entry.is_directory())
				{
					Entry entryToAdd = setup_entry(entry);
					entries.emplace_back(entryToAdd);
				}
				break;
			}
			case FilterOptions::ALL:
			{
				Entry entryToAdd = setup_entry(entry);
				entries.emplace_back(entryToAdd);
				break;
			}
			case FilterOptions::NONE:
			{
				Entry entryToAdd = setup_entry(entry);
				entries.emplace_back(entryToAdd);
				break;
			}
			default:
				break;
			}
		}
		sort_entries();
		return;
	}

	Entry setup_entry(const fs::directory_entry& entry) 
	{
		Entry e;
		e.entry = entry;
		e.textureId = M_texturesManager.decide_icon(entry);
		e.id = ID++;
		auto u8_str = (entry.path() == entry.path().root_path()) ? entry.path().u8string() : entry.path().filename().u8string();
		std::string utf8_path(u8_str.begin(), u8_str.end());
		e.name = Utils::to_display_sring(utf8_path);
		return e;
	}

	void set_filter_by(const FilterOptions& option) 
	{
		filterBy = option;
		return;
	}

	const FilterOptions get_filter_by() 
	{
		return filterBy;
	}

	void refresh(const fs::path& current_path)
	{
		if (current_path.empty())
			load_partitions();
		else 
		{
			load_entries_from_specific_path(current_path);
		} 
	}

	void navigate_to(const fs::path& path, const fs::path& current_path)
	{
		if (path.empty()) load_partitions();
		else if (path == "THIS PC") load_partitions();
		else load_entries_from_specific_path(path);
		
		undo_stack.push(current_path);

		if (!redo_stack.empty()) 
		{	
			while (!redo_stack.empty()) 
			{
				redo_stack.pop();
			}
		}
		return;
	}

	void to_lower(std::string& word)
	{
		for (auto& c : word) 
		{
			c = std::tolower(c);
		}
		return;
	}

	void search(const fs::path& path, std::string keyword)
	{
		if (path.empty())
		{
			return ;
		}
			
		entries.clear();

		const std::wstring needle = Utils::to_lowerW(Utils::utf8_to_path(keyword).wstring());

		std::error_code ec;
		fs::directory_iterator it(path, fs::directory_options::skip_permission_denied, ec);
		if (ec) return ;
		for (; it != fs::directory_iterator(); it.increment(ec))
		{
			if (ec) break;

			const fs::directory_entry& entry = *it;

			DWORD attr = GetFileAttributesW(entry.path().c_str());

			if (attr == INVALID_FILE_ATTRIBUTES)
				continue; // couldn't stat it, skip

			if (attr & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM))
				continue; // skip hidden/system

			const std::wstring name = Utils::to_lowerW(entry.path().filename().wstring());;

			if (name.find(needle) != std::wstring::npos)
			{
				Entry e = setup_entry(entry);
				entries.emplace_back(std::move(e));
			}
		}
		return;
	}

	const std::vector<Entry>& get_entries()
	{
		return entries;
	}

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

	void back(fs::path& current_path) 
	{
		if (undo_stack.empty()) return;

		fs::path path_to_undo;
		while (!undo_stack.empty()) 
		{
			if (undo_stack.top().empty()) 
			{
				path_to_undo = ""; undo_stack.pop();
				redo_stack.push(current_path);
				break;
			}
			else if (check_access(undo_stack.top()) == AccessResult::NOT_FOUND) undo_stack.pop();
			else
			{
				path_to_undo = undo_stack.top(); undo_stack.pop();
				redo_stack.push(current_path);
				break;
			}
		}
		if (path_to_undo.empty()) load_partitions();
		else load_entries_from_specific_path(path_to_undo);

		current_path = path_to_undo;   
	}

	bool can_go_forward() 
	{
		if (redo_stack.empty()) return false;

		return true;
	}

	bool can_go_back() 
	{
		return !undo_stack.empty();
	}

	void redo(fs::path& current_path)
	{
		if (redo_stack.empty()) return;
		fs::path path_to_redo;

		while (!redo_stack.empty())
		{
			AccessResult state = check_access(redo_stack.top());
			if (state == AccessResult::NOT_FOUND) redo_stack.pop();
			else
			{
				path_to_redo = redo_stack.top(); redo_stack.pop();
				undo_stack.push(current_path);
				load_entries_from_specific_path(path_to_redo);
				current_path = path_to_redo;
				break;
			}
		}
	}

	fs::path get_forward_path() 
	{
		if (!redo_stack.empty()) return redo_stack.top();
		else 
		{
			throw std::runtime_error("void redo(): there is no path to redo");
		}
	}

	bool is_subpath(const fs::path& child, const fs::path& parent)
	{
		std::error_code ec;

		auto childPath = fs::weakly_canonical(child, ec);
		if (ec) return false;

		auto parentPath = fs::weakly_canonical(parent, ec);
		if (ec) return false;

		auto [parentIt, childIt] = std::mismatch(parentPath.begin(), parentPath.end(), childPath.begin(), childPath.end());

		return parentIt == parentPath.end();
	}


		}
		filesCountProgress++;
	}


	
	void print_entries() 
	{
		for (const Entry& entry : entries) 
		{
			std::cout << entry.entry.path() << std::endl;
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





	
