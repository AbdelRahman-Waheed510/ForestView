#include "pchCore.h"
#include <timer.h>

void Timer::Restart() 
{
	m_elapsedTime = Microseconds(0);
	m_startTimePoint = Clock::now();
	m_running = true;
}

void Timer::Stop()
{
	if (m_running)
	{
		auto now = Clock::now();
		m_elapsedTime += std::chrono::duration_cast<Microseconds>(now - m_startTimePoint);
		m_running = false;
	}
}

void Timer::Resume()
{
	if (!m_running)
	{
		m_startTimePoint = Clock::now();
		m_running = true;
	}
}

const bool Timer::IsRunning() const { return m_running; }

float Timer::GetElapsedMicroseconds() const
{
	if (m_running)
	{
		auto now = Clock::now();
		return static_cast<float>((m_elapsedTime + std::chrono::duration_cast<Microseconds>(now - m_startTimePoint)).count());
	}
	return static_cast<float>(m_elapsedTime.count());
}

float Timer::GetElapsedSeconds() const
{
	return GetElapsedMicroseconds() * 0.000001f;
}

float Timer::GetElapsedMilliseconds() const
{
	return GetElapsedMicroseconds() * 0.001f;
}

void Timer::load_to_txt_file()
{
	float us = GetElapsedMicroseconds();
	std::ofstream speedLog("Log.txt", std::ios::app);
	if (speedLog.is_open())
	{
		speedLog << us << " MicroSeconds\n";
		speedLog << (us * 0.001f) << " MilliSeconds\n";
		speedLog << (us * 0.000001f) << " Seconds\n";
		speedLog << "=============================================================\n";
	}
}
