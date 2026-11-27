#ifndef __LOGGER_UTILITY_FUNCTIONS_HPP__
#define __LOGGER_UTILITY_FUNCTIONS_HPP__

#include "./TintinReporter.hpp"

namespace LoggerLib
{
	template <typename... Args> static void LogInfo(Args &&...messageContent)
	{
		Tintin_reporter::LogMessage(LogLevel::INFO, false, std::forward<Args>(messageContent)...);
	}

	template <typename... Args> static void LogWarning(Args &&...messageContent)
	{
		Tintin_reporter::LogMessage(LogLevel::WARNING, false, std::forward<Args>(messageContent)...);
	}

	template <typename... Args> static void LogError(Args &&...messageContent)
	{
		Tintin_reporter::LogMessage(LogLevel::ERROR, false, std::forward<Args>(messageContent)...);
	}

	template <typename... Args> static void LogCriticalError(Args &&...messageContent)
	{
		Tintin_reporter::LogMessage(LogLevel::CRITICAL_ERROR, false, std::forward<Args>(messageContent)...);
	}

	template <typename... Args> static void LogDebug(Args &&...messageContent)
	{
		Tintin_reporter::LogMessage(LogLevel::DEBUG, false, std::forward<Args>(messageContent)...);
	}
} // namespace LoggerLib

#endif // __UTILITY_FUNCTIONS_HPP__