module;
#include <condition_variable>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <queue>
#include <sstream>
#include <string_view>
#include <thread>

export module core:logger;

export namespace core {
class Logger {
  public:
	Logger();
	~Logger();
	Logger(const Logger &) = delete;
	Logger &operator=(const Logger &) noexcept = delete;
	Logger(Logger &&) = delete;
	Logger &operator=(Logger &&) noexcept = delete;

	template <typename... Args> static void Trace(const Args &...args) { get().push(build_message("[TRACE]\t", args...)); }

	template <typename... Args> static void Warning(const Args &...args) { get().push(build_message("[WARN]\t", args...)); }

	template <typename... Args> static void Error(const Args &...args) { get().push(build_message("[ERROR]\t", args...)); }

	template <typename... Args> static void Fatal(const Args &...args) { get().push(build_message("[FATAL]\t", args...)); }

	static void Shutdown() {
		if (instance) {
			instance->stop();
		}
	}

  private:
	static std::unique_ptr<Logger> instance;
	static std::once_flag init_flag;

	std::queue<std::string> m_Messages;
	std::mutex m_Mutex;
	std::condition_variable m_CV;
	std::thread m_Thread;
	bool m_StopRequested = false;
	std::ofstream m_FileHandle;

	static Logger &get();
	void push(std::string message);
	void process_messages();
	void stop();

	template <typename... Args> static std::string build_message(const char *prefix, const Args &...args) {
		std::ostringstream ss;
		ss << prefix;
		(ss << ... << args);
		return ss.str();
	}
};
} // namespace core
