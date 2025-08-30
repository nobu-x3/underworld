module;
#include <iomanip>
#include <memory>
#include <mutex>
#include <iostream>
#include <thread>

module core;
import :logger;

std::unique_ptr<Logger> Logger::instance = nullptr;
std::once_flag Logger::init_flag;

Logger::Logger() {
    // Create logs directory if it doesn't exist
    system("mkdir -p logs"); // For POSIX systems
    
    std::time_t t = std::time(nullptr);
    std::tm *tm = std::localtime(&t);
    std::ostringstream oss;
    oss << "logs/log" << std::put_time(tm, "%d-%m-%Y_%H%M%S") << ".log";
    m_FileHandle.open(oss.str(), std::ios::out | std::ios::app);
    
    m_Thread = std::thread(&Logger::process_messages, this);
}

Logger::~Logger() {
    stop();
}

Logger& Logger::get() {
    std::call_once(init_flag, []() {
        instance = std::unique_ptr<Logger>(new Logger());
    });
    return *instance;
}

void Logger::push(std::string message) {
    std::unique_lock<std::mutex> lock(m_Mutex);
    m_Messages.push(std::move(message));
    m_CV.notify_one();
}

void Logger::process_messages() {
    while (true) {
        std::unique_lock<std::mutex> lock(m_Mutex);
        
        // Wait for messages or stop request
        m_CV.wait(lock, [this] { 
            return !m_Messages.empty() || m_StopRequested; 
        });
        
        // Process all available messages
        while (!m_Messages.empty()) {
            auto message = std::move(m_Messages.front());
            m_Messages.pop();
            
            // Release lock during I/O operations
            lock.unlock();
            
            // Write to console
            std::cout << message << std::endl;
            
            // Write to file
            if (m_FileHandle.is_open()) {
                m_FileHandle << message << std::endl;
            }
            
            lock.lock();
        }
        
        if (m_StopRequested) {
            break;
        }
    }
}

void Logger::stop() {
    {
        std::unique_lock<std::mutex> lock(m_Mutex);
        m_StopRequested = true;
    }
    m_CV.notify_one();
    
    if (m_Thread.joinable()) {
        m_Thread.join();
    }
    
    if (m_FileHandle.is_open()) {
        m_FileHandle.close();
    }
}