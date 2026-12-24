#pragma once

#include <cstdio>
#include <cstdlib>
#include <format>
#include <print>
#include <string_view>
#include <utility>

namespace vku::log
{
	enum class Level
	{
		Info,
		Warning,
		Error
	};

	inline constexpr std::string_view ToString(Level level) noexcept
	{
		switch (level)
		{
			case Level::Info:
				return "INFO";
			case Level::Warning:
				return "WARN";
			case Level::Error:
				return "ERROR";
		}
		return "UNKNOWN";
	}

	template <typename... Args>
	inline void Write(Level level, std::string_view category, std::format_string<Args...> fmt, Args&&... args)
	{
		std::println("{} : {} : {}",
		             category,
		             ToString(level),
		             std::format(fmt, std::forward<Args>(args)...));
		std::fflush(stdout);
	}

	template <typename... Args>
	inline void Info(std::string_view category, std::format_string<Args...> fmt, Args&&... args)
	{
		Write(Level::Info, category, fmt, std::forward<Args>(args)...);
	}

	template <typename... Args>
	inline void Warning(std::string_view category, std::format_string<Args...> fmt, Args&&... args)
	{
		Write(Level::Warning, category, fmt, std::forward<Args>(args)...);
	}

	template <typename... Args>
	inline void Error(std::string_view category, std::format_string<Args...> fmt, Args&&... args)
	{
		Write(Level::Error, category, fmt, std::forward<Args>(args)...);
	}

	inline void Assert(bool condition, const char* file, int line, std::string_view message = {})
	{
		if (!condition)
		{
			std::println(stderr, "vku : ASSERTION FAILED : {} ({}:{})", message, file, line);
			std::fflush(stderr);
			std::abort();
		}
	}
}  // namespace vku::log

#define VKU_LOG_INFO(...)  ::vku::log::Info("vku", __VA_ARGS__);
#define VKU_LOG_WARN(...)  ::vku::log::Warning("vku", __VA_ARGS__);
#define VKU_LOG_ERROR(...) ::vku::log::Error("vku", __VA_ARGS__);

// Centralized assertion hook; swap the implementation here to change behavior.
#if defined(NDEBUG)
#define VKU_ASSERT(condition, ...) ((void) 0)
#else
#define VKU_ASSERT(condition, ...)                                                                                     \
	::vku::log::Assert(static_cast<bool>(condition), __FILE__, __LINE__ __VA_OPT__(, ) __VA_ARGS__)
#endif
