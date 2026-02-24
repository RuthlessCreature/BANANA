#pragma once
#include <functional>
#include <fstream>
#include <mutex>
#include <string>

enum class LogLevel { Info, Warn, Error };
using LogSink = std::function<void(LogLevel, const std::string&)>;

class Logger {
public:
  static Logger& Instance();
  void SetSink(LogSink sink);
  void SetFile(const std::string& path);
  void Log(LogLevel level, const std::string& msg);

private:
  Logger() = default;
  std::mutex mtx_;
  LogSink sink_;
  std::ofstream file_;
};
