#pragma once

#include <string>
#include <chrono>
#include <unordered_map>
#include <set>
#include <mutex>

#include "../ModLoader/string.h"

namespace logging {
    enum class LogLevel {
        trace,
        debug,
        info,
        warn,
        error,
        fatal,
    };
    static std::string log_level_names[] =
    {
        std::string{"trace"},
        std::string{"debug"},
        std::string{"info"},
        std::string{"warn"},
        std::string{"error"},
        std::string{"fatal"},
    };
    static std::string log_level_short_names[] =
    {
        std::string{"T"},
        std::string{"D"},
        std::string{"I"},
        std::string{"W"},
        std::string{"E"},
        std::string{"F"},
    };

    struct LogRecord
    {
        LogLevel level;
        std::chrono::system_clock::time_point time = std::chrono::system_clock::now();
        std::string_view message;

        LogRecord(LogLevel level, std::string_view message) : level(level), message(message) {}
    };

    class LogWriter
    {
        friend class Logger;
    public:
        virtual void log(const LogRecord& msg) = 0;
        virtual void flush() = 0;

        void set_level(LogLevel level) { this->level = level; }
        LogLevel get_level() const { return level; }
        bool should_log(LogLevel level) const { return this->level <= level; }
        void set_pattern(const std::string& pattern) { this->pattern = pattern; }
    protected:
        std::mutex mutex;
        LogLevel level = LogLevel::trace;
        std::string pattern = "%v";
        std::string format(const LogRecord& msg) {
            char* buf = new char[512];
            auto epoch = std::chrono::time_point_cast<std::chrono::milliseconds>(msg.time);
            std::string temp = pattern;
            ReplaceAll(temp, "%C", std::format("{0:%C}", epoch));
            ReplaceAll(temp, "%y", std::format("{0:%y}", epoch));
            ReplaceAll(temp, "%Y", std::format("{0:%Y}", epoch));

            ReplaceAll(temp, "%b", std::format("{0:%b}", epoch));
            ReplaceAll(temp, "%B", std::format("{0:%B}", epoch));
            ReplaceAll(temp, "%m", std::format("{0:%m}", epoch));

            ReplaceAll(temp, "%d", std::format("{0:%d}", epoch));
            ReplaceAll(temp, "%e", std::format("{0:%e}", epoch));

            ReplaceAll(temp, "%a", std::format("{0:%a}", epoch));
            ReplaceAll(temp, "%A", std::format("{0:%A}", epoch));
            ReplaceAll(temp, "%u", std::format("{0:%u}", epoch));
            ReplaceAll(temp, "%w", std::format("{0:%w}", epoch));

            ReplaceAll(temp, "%g", std::format("{0:%g}", epoch));
            ReplaceAll(temp, "%G", std::format("{0:%G}", epoch));
            ReplaceAll(temp, "%V", std::format("{0:%V}", epoch));

            ReplaceAll(temp, "%j", std::format("{0:%j}", epoch));
            ReplaceAll(temp, "%U", std::format("{0:%U}", epoch));
            ReplaceAll(temp, "%W", std::format("{0:%W}", epoch));

            ReplaceAll(temp, "%D", std::format("{0:%D}", epoch));
            ReplaceAll(temp, "%F", std::format("{0:%F}", epoch));
            ReplaceAll(temp, "%x", std::format("{0:%x}", epoch));

            ReplaceAll(temp, "%H", std::format("{0:%H}", epoch));
            ReplaceAll(temp, "%I", std::format("{0:%I}", epoch));
            ReplaceAll(temp, "%M", std::format("{0:%M}", epoch));
            ReplaceAll(temp, "%S", std::format("{0:%S}", epoch));
            ReplaceAll(temp, "%p", std::format("{0:%p}", epoch));
            ReplaceAll(temp, "%R", std::format("{0:%R}", epoch));
            ReplaceAll(temp, "%T", std::format("{0:%T}", epoch));
            ReplaceAll(temp, "%r", std::format("{0:%r}", epoch));
            ReplaceAll(temp, "%X", std::format("{0:%X}", epoch));

            ReplaceAll(temp, "%z", std::format("{0:%z}", epoch));
            ReplaceAll(temp, "%Z", std::format("{0:%Z}", epoch));

            ReplaceAll(temp, "%c", std::format("{0:%c}", epoch));

            ReplaceAll(temp, "%l", log_level_names[(int)msg.level]);
            ReplaceAll(temp, "%L", log_level_short_names[(int)msg.level]);
            ReplaceAll(temp, "%v", std::string{ msg.message });
            return temp;
        }
    private:
        void log_internal(const LogRecord& msg)
        {
            if (should_log(msg.level))
            {
                log(msg);
            }
        }
    };

    // tag list for writers that can not process tags
    static std::set<std::string> valid_tags = {
        "color"
    };

    class FileLogWriter : public LogWriter
    {
    public:
        FileLogWriter(const std::string& filename, bool truncate = false) : filename(filename) {
            if (truncate)
            {
                errno_t err = fopen_s(&file, filename.c_str(), "w");
                if (err)
                {
                    throw std::exception(("Couldn't open the log file at '" + filename + "'").c_str());
                }
                fflush(file);
                fclose(file);
            }
        }
        void log(const LogRecord& msg) override
        {
            std::lock_guard<std::mutex> guard(mutex);
            errno_t err = fopen_s(&file, filename.c_str(), "a");
            if (err)
            {
                throw std::exception(("Couldn't open the log file at '" + filename + "'").c_str());
            }
            std::string message = format(msg);
            message = stripTags(message);
            fwrite(message.data(), message.size(), sizeof(char), file);
        }
        void flush() override
        {
            std::lock_guard<std::mutex> guard(mutex);
            fflush(file);
            fclose(file);
        }
    private:
        std::string& stripTags(std::string &message)
        {
            size_t pos = 0;
            while (pos < message.length())
            {
                pos = message.find_first_of("<", pos);
                size_t end = message.find_first_of(">", pos);
                if (message.at(pos + 1) == '/')
                {
                    if (valid_tags.find(message.substr(pos + 2, end - (pos + 2))) != valid_tags.end())
                    {
                        message.erase(pos, end - pos + 1);
                    }
                }
                else {
                    std::string tag = message.substr(pos + 1, end - (pos + 1));
                    std::vector<std::string> parts = split(tag, "/");
                    if (valid_tags.find(parts[0]) != valid_tags.end())
                    {
                        message.erase(pos, end - pos + 1);
                    }
                }
                if (pos == std::string::npos)
                    break;
                pos++;
            }
            return message;
        }
        FILE* file = nullptr;
        const std::string filename;
    };

    class WinConsoleLogWriter : public LogWriter
    {
    public:
        void log(const LogRecord& msg) override
        {
            std::lock_guard<std::mutex> guard(mutex);
            HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
            std::string message = format(msg);
            size_t pos = 0;
            std::string part = "";
            while (pos < message.length())
            {
                char c = message.at(pos);
                switch (c) {
                case '%':
                    if (pos != message.length() - 1)
                    {
                        char flag = message.at(pos + 1);
                        if (flag == '^')
                        {
                            WriteConsole(handle, part.data(), (DWORD)part.length(), NULL, NULL);
                            SetConsoleTextAttribute(handle, log_level_colours[(int)msg.level]);
                            part.clear();
                            pos+=2;
                            break;
                        }
                        if (flag == '$')
                        {
                            WriteConsole(handle, part.data(), (DWORD)part.length(), NULL, NULL);
                            SetConsoleTextAttribute(handle, colours["reset"]);
                            part.clear();
                            pos+=2;
                            break;
                        }
                    }
                    part += c;
                    pos++;
                    break;
                case '<':
                    if (!processTag(handle, &pos, part, message))
                    {
                        part += c;
                        pos++;
                    }
                    break;
                default:
                    part += c;
                    pos++;
                }
            }
            if (!part.empty())
            {
                WriteConsole(handle, part.data(), (DWORD)part.length(), NULL, NULL);
                part.clear();
            }
        }
        void flush() override
        {
            // No flush for win console
        }
    private:
        bool processTag(HANDLE handle, size_t* pos, std::string& part, std::string& message) {
            size_t end = message.find_first_of('>', *pos);
            if (end != std::string::npos)
            {
                std::string tag = message.substr(*pos + 1, end - (*pos + 1));
                if (tag == "/color")
                {
                    WriteConsole(handle, part.data(), (DWORD)part.length(), NULL, NULL);
                    SetConsoleTextAttribute(handle, colours["reset"]);
                    part.clear();
                    *pos = end + 1;
                    return true;
                }
                auto tag_parts = split(tag, "/");
                if (tag_parts.size() >= 2)
                {
                    if (tag_parts[0] == "color")
                    {
                        if (colours.find(tag_parts[1]) != colours.end())
                        {
                            WriteConsole(handle, part.data(), (DWORD)part.length(), NULL, NULL);
                            SetConsoleTextAttribute(handle, colours[tag_parts[1]]);
                            part.clear();
                            *pos = end + 1;
                            return true;
                        }
                    }
                }
            }
            return false;
        }

        static inline WORD log_level_colours[] = {
            FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE ,
            FOREGROUND_BLUE | FOREGROUND_INTENSITY,
            FOREGROUND_GREEN,
            FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY,
            FOREGROUND_RED | FOREGROUND_INTENSITY,
            FOREGROUND_RED | FOREGROUND_GREEN | BACKGROUND_RED | FOREGROUND_INTENSITY
        };
        static inline std::unordered_map<std::string, WORD> colours = {
            {"reset", FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE},
            {"black", NULL},
            {"darkgrey", FOREGROUND_INTENSITY},
            {"red", FOREGROUND_RED},
            {"lightred", FOREGROUND_RED | FOREGROUND_INTENSITY},
            {"green", FOREGROUND_GREEN},
            {"lightgreen", FOREGROUND_GREEN | FOREGROUND_INTENSITY},
            {"blue", FOREGROUND_BLUE},
            {"lightblue", FOREGROUND_BLUE | FOREGROUND_INTENSITY},
            {"gold", FOREGROUND_RED | FOREGROUND_GREEN},
            {"yellow", FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY},
            {"purple", FOREGROUND_RED | FOREGROUND_BLUE},
            {"pink", FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY},
            {"darkcyan", FOREGROUND_GREEN | FOREGROUND_BLUE},
            {"cyan", FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY},
            {"grey", FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE},
            {"white", FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY},
        };
    };

    class Logger
    {
    public:
        Logger(std::string name) : name(std::move(name)) {};
        template<typename iterator>
        Logger(std::string name, iterator begin, iterator end) : name(std::move(name)) {
            writers = std::set(begin, end);
        };
        template<typename... Args>
        void log(LogLevel level, std::format_string<Args...> fmt, Args&&... args) {
            std::string buf;
            std::vformat_to(std::back_inserter(buf), fmt.get(), std::make_format_args(args...));
            buf.append("\n");
            LogRecord log_msg = LogRecord(level, buf);
            for (auto& writer : writers)
            {
                writer->log_internal(log_msg);
                writer->flush();
            }
        }
        template<typename... Args>
        void trace(std::format_string<Args...> fmt, Args&& ...args) { log(LogLevel::trace, fmt, std::forward<Args>(args)...); }
        template<typename... Args>
        void debug(std::format_string<Args...> fmt, Args&& ...args) { log(LogLevel::debug, fmt, std::forward<Args>(args)...); }
        template<typename... Args>
        void info(std::format_string<Args...> fmt, Args&& ...args) { log(LogLevel::info, fmt, std::forward<Args>(args)...); }
        template<typename... Args>
        void warn(std::format_string<Args...> fmt, Args&& ...args) { log(LogLevel::warn, fmt, std::forward<Args>(args)...); }
        template<typename... Args>
        void error(std::format_string<Args...> fmt, Args&& ...args) { log(LogLevel::error, fmt, std::forward<Args>(args)...); }
        template<typename... Args>
        void fatal(std::format_string<Args...> fmt, Args&& ...args) { log(LogLevel::fatal, fmt, std::forward<Args>(args)...); }
        void set_level(LogLevel level) { this->level = level; }
        static void setDefaultLogger(std::shared_ptr<Logger> logger) { default_logger = logger; }
        static std::shared_ptr<Logger> getDefaultLogger() { return default_logger; }
        static void registerLogger(std::shared_ptr<Logger> logger)
        {
            if (loggers.find(logger->name) != loggers.end())
                throw std::exception(("Logger with name '" + logger->name + "' already registered!").c_str());
            loggers[logger->name] = logger;
        }
        static std::shared_ptr<Logger> getLogger(std::string name) {
            return loggers[name];
        }
    private:
        std::set<std::shared_ptr<LogWriter>> writers;
        std::string name;
        LogLevel level = LogLevel::trace;
        inline static std::shared_ptr<Logger> default_logger = std::make_shared<Logger>("");
        inline static std::unordered_map<std::string, std::shared_ptr<Logger>> loggers;
    };

    template<typename... Args>
    static void log(std::format_string<Args...> fmt, Args&& ...args) { Logger::getDefaultLogger()->log(fmt, std::forward<Args>(args)...); }
    template<typename... Args>
    static void trace(std::format_string<Args...> fmt, Args&& ...args) { Logger::getDefaultLogger()->trace(fmt, std::forward<Args>(args)...); }
    template<typename... Args>
    static void debug(std::format_string<Args...> fmt, Args&& ...args) { Logger::getDefaultLogger()->debug(fmt, std::forward<Args>(args)...); }
    template<typename... Args>
    static void info(std::format_string<Args...> fmt, Args&& ...args) { Logger::getDefaultLogger()->info(fmt, std::forward<Args>(args)...); }
    template<typename... Args>
    static void warn(std::format_string<Args...> fmt, Args&& ...args) { Logger::getDefaultLogger()->warn(fmt, std::forward<Args>(args)...); }
    template<typename... Args>
    static void error(std::format_string<Args...> fmt, Args&& ...args) { Logger::getDefaultLogger()->error(fmt, std::forward<Args>(args)...); }
    template<typename... Args>
    static void fatal(std::format_string<Args...> fmt, Args&& ...args) { Logger::getDefaultLogger()->fatal(fmt, std::forward<Args>(args)...); }
    static void set_level(LogLevel level) { Logger::getDefaultLogger()->set_level(level); }
    static void registerLogger(std::shared_ptr<Logger> logger)
    {
        Logger::registerLogger(logger);
    }
}