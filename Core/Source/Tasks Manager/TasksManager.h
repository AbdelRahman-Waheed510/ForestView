#pragma once
#include "fileOperations.h"
#include "Types/types.h"

namespace fs = std::filesystem;

enum class TaskType
{
NONE,
COPY_PASTE,
_DELETE,
CUT,
FIND_EMPTY_DIRECTORIES,
FIND_DUPLICATE_FILES,
FIND_LARGEST_FILES,
COMBINE_FILES_CONTENTS,
GET_EXTENTIONS,
};

static std::atomic<int> s_CopyPasteTasksCount{ 0 };
static std::atomic<int> s_DeleteTasksCount{ 0 };

static int get_copy_paste_Tasks_count() 
{
	return s_CopyPasteTasksCount.load();
}
static int get_delete_Tasks_count()
{
	return s_DeleteTasksCount.load();
}

class Task
{
protected:
	TaskType m_taskType;
	std::thread m_worker;

	std::atomic<bool> m_finished{ false };
	std::atomic<bool> m_cancelRequest{ false };
public:

	Task(TaskType type) : m_taskType(type) {}
	virtual ~Task() = default;

	virtual void Execute() = 0;

	void Run() 
	{
		if (!CanStart()) return;
		Execute();
	}

	bool CanStart() const
	{
		return !m_worker.joinable() && !m_finished.load();
	}

	void Join()
	{
		if (m_worker.joinable()) m_worker.join();
	}

	bool IsFinished() const
	{
		return m_finished.load();
	}

	bool IsRunning() const
	{
		return m_worker.joinable() && !m_finished.load();
	}

	bool IsCanceled() const
	{
		return m_cancelRequest.load();
	}

	TaskType GetTaskType() const
	{
		return m_taskType;
	}

	void Finish() 
	{
		m_finished.store(true);
	}

	void CancelOperation() 
	{
		m_cancelRequest.store(true);
	}
};

class CopyTask : public Task 
{
private:
	std::string m_sourceName;
	std::string m_destinationName;

	fs::path m_source;
	fs::path m_destination;
	double m_totalSize = 0.0;
	int m_totalfilesCount = 0;
	std::atomic<double> m_sizeProgress{ 0.0 };
	std::atomic<int> m_filesCountProgress{0};
	bool m_isClosing = false;

	std::chrono::steady_clock::time_point m_start;
	std::chrono::steady_clock::time_point m_end;
	double m_sizeProgressTemp = 0.0;
	double m_currentSpeed = 0.0;


	CopyReturn m_result;
public:

	CopyTask(
		const fs::path& source,
		const fs::path& dest,
		double totalsize,
		int totalcount) :
		Task(TaskType::COPY_PASTE),
		m_source(source),
		m_destination(dest),
		m_totalSize(totalsize),
		m_totalfilesCount(totalcount)
	{
		m_sourceName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_source.filename())), 25);
		m_destinationName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_destination.filename())), 25);
		++s_CopyPasteTasksCount;
	}

	void Execute() override
	{
		Start();
		m_worker = std::thread([this]()
			{
				try
				{
					m_result = FileOperations::copy_paste(
						m_source,
						m_destination,
						m_sizeProgress,
						m_filesCountProgress,
						m_cancelRequest
					);
				}
				catch (const std::exception& e)
				{
					std::cerr << "CopyTask operation failed: " << e.what() << '\n';
				}
				catch (...)
				{
					std::cerr << "CopyTask failed with an unknown exception.\n";
				}
				Finish();
			});
	}

	const CopyReturn& GetResult() const
	{
		return m_result;
	}
	const std::string& GetSourceName() const
	{
		return m_sourceName;
	}
	const std::string& GetDestName() const
	{
		return m_destinationName;
	}

	fs::path GetSourcePath() const
	{
		return m_source;
	}

	fs::path GetDestPath() const
	{
		return m_destination;
	}

	int GetTotalFilesCount() const 
	{
		return m_totalfilesCount;
	}

	double GetCopiedSize() 
	{
		return m_sizeProgress.load();
	}

	double GetTotalSize()
	{
		return m_totalSize;
	}

	int GetCopiedFilesCount() 
	{
		return m_filesCountProgress.load();
	}

	double GetRatioCompleted() 
	{
		return (m_totalSize > 0.0) ? m_sizeProgress.load() / m_totalSize: 0.0;
	}

	void Start()
	{
		m_start = std::chrono::steady_clock::now();
	}
	void End()
	{
		m_end = std::chrono::steady_clock::now();
	}
	double GetDuration() const
	{
		return std::chrono::duration<double>(m_end - m_start).count();
	}
	void SetSizeProgressStamp(const double progress)
	{
		m_sizeProgressTemp = progress;
	}
	double GetSizeProgressStamp() const
	{
		return m_sizeProgressTemp;
	}

	void SetCurrentSpeed(double s)
	{
		m_currentSpeed = s;
	}

	double GetCurrentSpeed() const
	{
		return m_currentSpeed;
	}

	void UpdateSpeed(double interval = 0.5)
	{
		End();

		double duration = GetDuration();

		if (duration >= interval)
		{
			double bytesInThisSliceOfTime = m_sizeProgress.load() - m_sizeProgressTemp;

			m_currentSpeed = (bytesInThisSliceOfTime / 1048576.0) / duration;

			// To reset after every 0.5 seconds so the speed will be acurate not just accumulate over time 
			m_sizeProgressTemp = m_sizeProgress;
			m_start = m_end;
		}
	}

};

class CutTask : public Task 
{
private:
	std::string m_sourceName;
	std::string m_destinationName;

	fs::path m_source;
	fs::path m_destination;
	double m_totalSize = 0.0;
	int m_totalfilesCount = 0;
	std::atomic<double> m_sizeProgress{ 0.0 };
	std::atomic<int> m_filesCountProgress{ 0 };
	bool m_isClosing = false;

	// Attributes for the speed calculations
	std::chrono::steady_clock::time_point m_start;
	std::chrono::steady_clock::time_point m_end;
	double m_sizeProgressTemp = 0.0;
	double m_currentSpeed = 0.0;

	CopyReturn m_result;
public:

	CutTask(
		const fs::path& source,
		const fs::path& dest,
		double totalSize,
		int totalcount) :
		Task(TaskType::CUT),
		m_source(source),
		m_destination(dest),
		m_totalSize(totalSize),
		m_totalfilesCount(totalcount)
	{
		m_sourceName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_source.filename())), 25);
		m_destinationName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_destination.filename())), 25);
	}

	void Execute() override
	{
		Start();
		m_worker = std::thread([this]()
			{
				try
				{
					m_result = FileOperations::cut_paste
					(
						m_source,
						m_destination,
						m_sizeProgress,
						m_filesCountProgress,
						m_cancelRequest
					);
				}
				catch (const std::exception& e)
				{
					std::cerr << "CutTask operation failed: " << e.what() << '\n';
				}
				catch (...)
				{
					std::cerr << "CutTask failed with an unknown exception.\n";
				}
				Finish();
			});
	}

	const CopyReturn& GetResult() const
	{
		return m_result;
	}
	const std::string& GetSourceName() const
	{
		return m_sourceName;
	}
	const std::string& GetDestName() const
	{
		return m_destinationName;
	}

	fs::path GetSourcePath() const
	{
		return m_source;
	}

	fs::path GetDestPath() const
	{
		return m_destination;
	}

	int GetTotalFilesCount() const
	{
		return m_totalfilesCount;
	}

	double GetCopiedSize()
	{
		return m_sizeProgress.load();
	}

	double GetTotalSize()
	{
		return m_totalSize;
	}

	int GetCopiedFilesCount()
	{
		return m_filesCountProgress.load();
	}

	double GetPercentageCompleted()
	{
		return (m_totalSize > 0.0) ? (m_sizeProgress.load() / m_totalSize) * 100.0 : 0.0;
	}

	void Start()
	{
		m_start = std::chrono::steady_clock::now();
	}
	void End()
	{
		m_end = std::chrono::steady_clock::now();
	}
	double GetDuration() const
	{
		return std::chrono::duration<double>(m_end - m_start).count();
	}
	void SetSizeProgressStamp(const double progress)
	{
		m_sizeProgressTemp = progress;
	}
	double GetSizeProgressStamp() const
	{
		return m_sizeProgressTemp;
	}

	void SetCurrentSpeed(double s)
	{
		m_currentSpeed = s;
	}

	double GetCurrentSpeed() const
	{
		return m_currentSpeed;
	}

	void UpdateSpeed(double interval = 0.5)
	{
		End();

		double duration = GetDuration();

		if (duration >= interval)
		{
			double bytesInThisSliceOfTime = m_sizeProgress.load() - m_sizeProgressTemp;

			m_currentSpeed = (bytesInThisSliceOfTime / 1048576.0) / duration;

			// To reset after every 0.5 seconds so the speed will be acurate not just accumulate over time 
			m_sizeProgressTemp = m_sizeProgress;
			m_start = m_end;
		}
	}
};

class DeleteTask : public Task 
{
private:
	std::string m_sourceName;

	fs::path m_source;

public:
	DeleteTask(const fs::path& source) : Task(TaskType::_DELETE), m_source(source)
	{
		m_sourceName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_source.filename())), 25);
		++s_DeleteTasksCount;
	}

	void Execute() override
	{
		m_worker = std::thread([this]()
			{
				Timer t(true);
				try
				{
					FileOperations::recycleBin_delete(m_source);
				}
				catch (const std::exception& e)
				{
					std::cerr << "DeleteTask operation failed: " << e.what() << '\n';
				}
				catch (...)
				{
					std::cerr << "DeleteTask failed with an unknown exception.\n";
				}
				std::cout << "time taken by delete: " << t.GetElapsedSeconds() << std::endl;

				t.Restart();
				Finish();
			});
	}

	fs::path GetSource() const 
	{
		return m_source;
	}

	const std::string& GetSourceName() const
	{
		return m_sourceName;
	}
};

class FindEmptyDirectoriesTask : public Task
{
private:
	std::string m_sourceName;
	fs::path m_source;

	std::vector<EmptyFolder>& m_result;
public:

	FindEmptyDirectoriesTask(const fs::path& p, std::vector<EmptyFolder>& r) :
		Task(TaskType::FIND_EMPTY_DIRECTORIES),
		m_source(p),
		m_result(r)
	{
		m_sourceName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_source.filename())), 25);
	}

	void Execute() override
	{
		m_worker = std::thread([this]()
			{
				std::vector<EmptyFolder> temp;
				try
				{
					FileOperations::find_empty_folders(m_source, temp, m_cancelRequest);
				}
				catch (const std::exception& e)
				{
					std::cerr << "FindEmptyDirectoriesTask operation failed: " << e.what() << '\n';
				}
				catch (...)
				{
					std::cerr << "FindEmptyDirectoriesTask failed with an unknown exception.\n";
				}
				m_result = std::move(temp);
				Finish();
			});
	}

	const std::string& GetSourceName() const
	{
		return m_sourceName;
	}

};

class FindDuplicateFilesTask : public Task
{
	std::string m_sourceName;
	fs::path m_source;

	std::vector<Duplicate>& m_result;
public:

	FindDuplicateFilesTask(const fs::path& p, std::vector<Duplicate>& r) :
		Task(TaskType::FIND_DUPLICATE_FILES),
		m_source(p),
		m_result(r)
	{
		m_sourceName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_source.filename())), 25);
	}

	void Execute() override
	{
		m_worker = std::thread([this]()
			{
				std::vector<Duplicate> temp;
				try
				{
					FileOperations::find_duplicates(temp, m_source, m_cancelRequest);

				}
				catch (const std::exception& e)
				{
					std::cerr << "FindDuplicateFilesTask operation failed: " << e.what() << '\n';
				}
				catch (...)
				{
					std::cerr << "FindDuplicateFilesTask failed with an unknown exception.\n";
				}
				m_result = std::move(temp);
				Finish();
			});
	}


	const std::string& GetSourceName() const
	{
		return m_sourceName;
	}
};

class FindLargestFilesTask : public Task
{
	std::string m_sourceName;
	fs::path m_source;

	std::vector<LargestFile>& m_result;

	double m_maxSize;
public:

	FindLargestFilesTask(const fs::path& p,  std::vector<LargestFile>& r, double maxsize) :
		Task(TaskType::FIND_LARGEST_FILES),
		m_source(p),
		m_result(r),
		m_maxSize(maxsize)
	{
		m_sourceName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_source.filename())), 25);
	}

	void Execute() override
	{
		m_worker = std::thread([this]()
			{
				std::vector<LargestFile> temp;
				try
				{
					FileOperations::find_largest_files(temp, m_source, m_cancelRequest, m_maxSize);
				}
				catch (const std::exception& e)
				{
					std::cerr << "FindLargestFilesTask operation failed: " << e.what() << '\n';
				}
				catch (...)
				{
					std::cerr << "FindLargestFilesTask failed with an unknown exception.\n";
				}
				m_result = std::move(temp);
				Finish();
			});
	}


	const std::string& GetSourceName() const
	{
		return m_sourceName;
	}
};

class CombineFilesTask : public Task
{
	std::string m_sourceName;
	std::string m_destenationName;

	fs::path m_source;
	fs::path m_dest;

	fs::path m_fileInProgressNow;

	std::unordered_set<std::string> m_includedExtentions;
	std::unordered_set<fs::path> m_execludedDirectories;

	bool m_recuirsive;
public:

	CombineFilesTask(
		const fs::path& source,
		const fs::path& dest,
		std::unordered_set<std::string>& includedExtentions, 
		std::unordered_set<fs::path>& execludedDirectories,
		bool rec) :
		Task(TaskType::COMBINE_FILES_CONTENTS),
		m_source(source),
		m_dest(dest),
		m_includedExtentions(includedExtentions),
		m_execludedDirectories(execludedDirectories),
		m_recuirsive(rec)
	{
		m_sourceName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_source.filename())), 25);
		m_destenationName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_dest.filename())), 25);

	}

	void Execute() override
	{
		m_worker = std::thread([this]()
			{
				try
				{
					FileCombiner::Combine(m_dest, m_source, m_includedExtentions, m_execludedDirectories, m_recuirsive, m_cancelRequest);
				}
				catch (const std::exception& e)
				{
					std::cerr << "CombineFilesTask operation failed: " << e.what() << '\n';
				}
				catch (...)
				{
					std::cerr << "CombineFilesTask failed with an unknown exception.\n";
				}
				Finish();
			});
	}

	const std::string& GetSourceName() const
	{
		return m_sourceName;
	}
	const std::string& GetDestName() const
	{
		return m_destenationName;
	}

	std::string GetFileInProgress() const
	{
		return Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_fileInProgressNow.filename())), 25);
	}
};

class GetExtenitonsTask : public Task
{
	std::string m_sourceName;
	fs::path m_source;

	std::vector<ExtentionSelected>& m_selectedExtentions;

	bool m_recuirsive;
public:

	GetExtenitonsTask(
		const fs::path& source,
		std::vector<ExtentionSelected>& selectedExtentions,
		bool rec) :
		Task(TaskType::GET_EXTENTIONS),
		m_source(source),
		m_selectedExtentions(selectedExtentions),
		m_recuirsive(rec)
	{
		m_sourceName = Utils::reform_string(Utils::to_display_sring(Utils::path_to_utf8(m_source.filename())), 25);
	}

	void Execute() override
	{
		m_worker = std::thread([this]()
			{
				std::vector<ExtentionSelected> temp;
				try
				{
					FileOperations::get_extentions_from_path(m_source, temp, m_recuirsive, m_cancelRequest);
				}
				catch (const std::exception& e)
				{
					std::cerr << "GetExtenitonsTask operation failed: " << e.what() << '\n';
				}
				catch (...)
				{
					std::cerr << "GetExtenitonsTask failed with an unknown exception.\n";
				}
				m_selectedExtentions = std::move(temp);
				Finish();
			});
	}

	const std::string& GetSourceName() const
	{
		return m_sourceName;
	}
};
	}
};