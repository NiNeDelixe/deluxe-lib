#ifndef LOGGER_LOGGERPROVIDER_HPP
#define LOGGER_LOGGERPROVIDER_HPP

#include "deluxe_lib/core/core.hpp"

#include <iostream>
#include <ostream>
#include <istream>
#include <optional>
#include <syncstream>

#define DECLARE_OPERATOR_OUT(Type) \
std::ostream& operator<<(Type data) \
{ \
    return m_out << data; \
}

enum class LogLevel 
{
    Debug, Info, Warning, Error
};

/// @brief Provider for logging in deluxe-lib
class LoggerProvider
{
    DL_DELETE_COPY(LoggerProvider)

private:
    using Logger = std::function<void(LogLevel, std::string_view)>;

public:
    static void setLogger(Logger logger) 
    {
        m_logger.store(std::make_shared<Logger>(std::move(logger)));
    }

    static void setLogger(std::ostream& stream) 
    {
        setLogger([&stream](LogLevel level, std::string_view message) 
        {
            write(stream, level, message);
        });
    }

    static void resetLogger() 
    {
        setLogger(std::cout);
    }

    static void log(LogLevel level, std::string_view message) 
    {
        const auto logger = m_logger.load();
        (*logger)(level, message);
    }

private:
    static std::ostream& write(std::ostream& stream, LogLevel level, std::string_view message) 
    {
        const char* levels[] = { "DEBUG", "INFO", "WARNING", "ERROR" };

        return stream
            << "[" << levels[static_cast<int>(level)]
            << "] " << message << std::endl;
    }

    inline static std::atomic<std::shared_ptr<Logger>> m_logger
    {
        std::make_shared<Logger>([](LogLevel level, std::string_view message) 
        {
            write(std::cout, level, message);
        })
    };
};

#endif // LOGGER_LOGGERPROVIDER_HPP
