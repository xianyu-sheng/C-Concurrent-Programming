#pragma once
#include <string>
#include <deque>
#include <mutex>
#include <fstream>
#include <thread>

class FileLogger {
public:
    static void initialize(const char* filepath);
    //静态对象指针
    static FileLogger* instance();
    //日志登记函数
    void log(const std::string& message);
    //析构函数
     ~FileLogger();   

private:
    FileLogger(const char* filepath);
                       // 新增析构
    void writeTofile();
    void stop();                         // 新增：请求线程退出

    static FileLogger* instance_;
    std::deque<std::string> messages;
    std::mutex mutex_;
    std::ofstream fout;
    std::thread writerThread;
    bool stopFlag = false;               // 新增：退出标志
};