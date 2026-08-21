#pragma once

#include <exception>

class SE_Exception : std::exception
{
private:
    const unsigned int code;
public:
    SE_Exception() noexcept : SE_Exception{ 0 } {};
    SE_Exception(unsigned int _Code) noexcept : code{ _Code } {};
    SE_Exception(const char* const _Message, unsigned int _Code) noexcept : code{ _Code }, std::exception(_Message) {};
    constexpr unsigned int getSeCode() const noexcept { return code; }
};

void initCrashDump();
