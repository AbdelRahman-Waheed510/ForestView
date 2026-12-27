#pragma once 

class Timer
{
private:
	using Clock = std::chrono::high_resolution_clock;
	using Microseconds = std::chrono::microseconds;

	Clock::time_point m_startTimePoint;
	Microseconds m_elapsedTime{ 0 };
	bool m_running = false;

public:
	Timer(bool startTheTimer = false)
	{
		if (startTheTimer)
		{
			Restart();
		}
	}

	void Restart();

	void Stop();

	void Resume();

	const bool IsRunning() const;

	float GetElapsedMicroseconds() const;

	float GetElapsedSeconds() const;

	float GetElapsedMilliseconds() const;

	void load_to_txt_file();
};
