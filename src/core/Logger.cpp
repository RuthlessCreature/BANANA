#include "Logger.h"
#include <chrono>
#include <iomanip>
#include <sstream>

Logger& Logger::Instance() {
  static Logger inst;
  return inst;
}

void Logger::SetSink(LogSink sink) {
  std::lock_guard<std::mutex> lock(mtx_);
  sink_ = std::move(sink);
}

void Logger::SetFile(const std::string& path) {
  std::lock_guard<std::mutex> lock(mtx_);
  file_.open(path, std::ios::out | std::ios::app);
}

void Logger::Log(LogLevel level, const std::string& msg) {
  std::lock_guard<std::mutex> lock(mtx_);

  auto now = std::chrono::system_clock::now();
  auto t = std::chrono::system_clock::to_time_t(now);
  std::tm tm{};
#if defined(_WIN32)
  localtime_s(&tm, &t);
#else
  localtime_r(&t, &tm);
#endif

  std::ostringstream oss;
  oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << " ";
  if (level == LogLevel::Info) oss << "[INFO] ";
  else if (level == LogLevel::Warn) oss << "[WARN] ";
  else oss << "[ERROR] ";
  oss << msg;

  if (file_.is_open()) {
    file_ << oss.str() << std::endl;
  }
  if (sink_) {
    sink_(level, oss.str());
  }
}
