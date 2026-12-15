#include <doctest.h>
#include "tests/test_macros.h"

#include <fstream>
#include <windows.h>

#include "src/logging/logger.h"

TEST_SUITE("Logging")
{
    class TestLogWriter : public ::logging::LogWriter
    {
    public:
        TestLogWriter() {
        }
        void log(const ::logging::LogRecord& msg) override
        {
            std::string message = format(msg);
            msgs.emplace_back(message);
        }
        void flush() override
        {
        }
    public:
        std::vector<std::string> msgs;
    };

    TEST_CASE("Logging")
    {
        auto writers = std::vector<std::shared_ptr<::logging::LogWriter>>();
        auto writer = std::make_shared<TestLogWriter>();
        writer->set_pattern("[%Y-%m-%d %H:%M:%S] [%l] %v");
        writers.push_back(writer);
        auto logger = std::make_shared<::logging::Logger>("Test", writers.begin(), writers.end());

        REQUIRE(writer->msgs.size() == 0);

        SUBCASE("TRACE")
        {
            writer->set_level(::logging::LogLevel::trace);
            int msg_count = 0;
            logger->error("Error Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log INFO message.");
            logger->warn("Warn Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log ERROR message.");
            logger->info("Info Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log WARN message.");
            logger->debug("Debug Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log DEBUG message.");
            logger->trace("Trace Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log TRACE message.");
        }

        SUBCASE("DEBUG")
        {
            writer->set_level(::logging::LogLevel::debug);
            int msg_count = 0;
            logger->error("Error Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log INFO message.");
            logger->warn("Warn Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log ERROR message.");
            logger->info("Info Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log WARN message.");
            logger->debug("Debug Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log DEBUG message.");
            logger->trace("Trace Test");
            TEST_COND(writer->msgs.size() != msg_count, "Logger did log TRACE message.");
        }

        SUBCASE("INFO")
        {
            writer->set_level(::logging::LogLevel::info);
            int msg_count = 0;
            logger->error("Error Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log INFO message.");
            logger->warn("Warn Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log ERROR message.");
            logger->info("Info Test");
            msg_count++;
            TEST_COND(writer->msgs.size() != msg_count, "Logger didn't log WARN message.");
            logger->debug("Debug Test");
            TEST_COND(writer->msgs.size() != msg_count, "Logger did log DEBUG message.");
            logger->trace("Trace Test");
            TEST_COND(writer->msgs.size() != msg_count, "Logger did log TRACE message.");
        }
    }

    TEST_CASE("WinConsoleLogging" * doctest::timeout(5.0))
    {
        AllocConsole();

        auto writers = std::vector<std::shared_ptr<::logging::LogWriter>>();
        auto writer = std::make_shared<::logging::WinConsoleLogWriter>();
        writer->set_pattern("[%Y-%m-%d %H:%M:%S] [%l] %v");
        writers.push_back(writer);
        auto logger = std::make_shared<::logging::Logger>("Test", writers.begin(), writers.end());

        logger->info("<test/Test>TestTestTest<test/Test>Test");

        FreeConsole();
    }

    TEST_CASE("FileLogging" * doctest::timeout(5.0))
    {
        const char* filename = "./tests/test.txt";
        auto writers = std::vector<std::shared_ptr<::logging::LogWriter>>();
        auto writer = std::make_shared<::logging::FileLogWriter>(filename);
        writer->set_pattern("[%Y-%m-%d %H:%M:%S] [%l] %v");
        writers.push_back(writer);
        auto logger = std::make_shared<::logging::Logger>("Test", writers.begin(), writers.end());

        logger->info("<test/Test>TestTestTest<test/Test>Test");
        std::ifstream s = std::ifstream(filename);
        std::string line;
        std::getline(s, line);
        TEST_COND(line.empty(), "Logger didn't write to output.");
        writer->flush();
        std::remove(filename);
    }
}
