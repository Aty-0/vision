#pragma once
#include <core/singleton.hpp>
#include <source_location>
#include <format>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <mutex>

namespace vision::core {
    class logger : public singleton<logger> {
        public:
            enum class level {
                Debug = 0,
                Warning,
                Error, 
                Fatal
            };

            logger() = default;
            ~logger();


            template<typename... Args>
            void print(logger::level level, const std::source_location source, std::format_string<Args...> fmt, Args&&... args);        

            // Save log file by path
            void save(std::string_view path);
            // Clear log buffer 
            void clear();
        private:
            void print_impl(logger::level level, const std::source_location source, std::string_view text);   
            
            std::mutex m_mutex;
            std::ofstream m_file;     
            std::basic_stringbuf<char> m_buffer;        
    };
    
    template<typename... Args>
    inline void logger::print(logger::level level, const std::source_location source, 
        std::format_string<Args...> fmt, Args&&... args) {        
        print_impl(level, source, std::format(fmt, std::forward<Args>(args)...));
    }

    static inline auto& log = vision::core::logger::instance();

    template<typename... Args>
    inline static void vision_assert(bool condition, std::format_string<Args...> fmt, Args&&... args) {
        if (!(condition)) {
            log.print(logger::level::Fatal, std::source_location::current(), 
                "assertion Failed: {}", std::format(fmt, std::forward<Args>(args)...));         
        }
    }

    static inline std::string_view levelToStr(logger::level level) {
        switch (level) {
            case logger::level::Debug:
                return "debug";
            case logger::level::Warning:
                return "warning";
            case logger::level::Error:
                return "error";
            case logger::level::Fatal:
                return "fatal";                    
        }
        return "none";
    }

#ifdef VISION_USE_ANSI_COLORS
    static inline std::string_view levelToColorStr(logger::level level) {
        switch (level) {
            case logger::level::Debug:
                return "37";
            case logger::level::Warning:
                return "33";
            case logger::level::Error:
                return "31";
            case logger::level::Fatal:
                return "41";                    
        }
        return "0";
    }
#endif

    inline logger::~logger() {
        clear();
        if (m_file.is_open()) {
            m_file.close();
        }
    }
    
    inline void logger::clear() {
        std::lock_guard lock { m_mutex };
        m_buffer.str("");
        m_buffer.pubseekpos(0);
    }

    inline void logger::print_impl(logger::level level, const std::source_location source, std::string_view text) {
        const auto line = std::format("[{}] [{} line: {}]: {}\n", levelToStr(level), source.function_name(), source.line(), text.data());
        {
            std::lock_guard lock { m_mutex };
            m_buffer.sputn(line.data(), line.size());
#ifdef VISION_USE_ANSI_COLORS
            std::printf("\033[%sm%s\033[0m", levelToColorStr(level), line.data());
#else
            std::printf("%s", line.data());
#endif
        }

        // Throw error if we are get a fatal log level 
        if (level == logger::level::Fatal) {
            throw std::runtime_error("logger received fatal log level");
        }
    }
    
    inline void logger::save(std::string_view path) {
        std::unique_lock lock { m_mutex };
        m_file.open(path.data(), std::ios_base::out);
        if (!m_file.is_open()) {
            lock.unlock();
            return;
        }
        
        m_file << m_buffer.str();
        m_file.close();
    }

    [[noreturn]] inline static void unreachable() {
        #if defined(_MSC_VER) && !defined(__clang__)
            __assume(false);
        #else
            __builtin_unreachable();
        #endif
    }
}

#if defined(DEBUG) || defined(_DEBUG)
    #define VISION_IS_DEBUG 
#endif

#define VISION_ASSERT(cond, fmt, ...) vision::core::vision_assert(cond, fmt, ##__VA_ARGS__)                                                                                                                    

#ifdef VISION_IS_DEBUG
    #define VISION_DEBUG(fmt, ...) vision::core::log.print(vision::core::logger::level::Debug, std::source_location::current(), fmt, ##__VA_ARGS__)
#else 
    #define VISION_DEBUG(fmt, ...) 
#endif

#define VISION_WARN(fmt, ...) vision::core::log.print(vision::core::logger::level::Warning, std::source_location::current(), fmt, ##__VA_ARGS__)
#define VISION_ERROR(fmt, ...) vision::core::log.print(vision::core::logger::level::Error,  std::source_location::current(), fmt, ##__VA_ARGS__)
#define VISION_FATAL(fmt, ...) vision::core::log.print(vision::core::logger::level::Fatal, std::source_location::current(), fmt, ##__VA_ARGS__)
