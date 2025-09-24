#include "FileLogger.h"
#include <iostream>

int main() {
    // 1. 初始化日志器
    FileLogger::initialize("run.log");

    // 2. 多线程并发写日志
    std::thread t1([] {
        for (int i = 0; i < 100; ++i)
            FileLogger::instance()->log("t1: " + std::to_string(i));
    });
    std::thread t2([] {
        for (int i = 0; i < 100; ++i)
            FileLogger::instance()->log("t2: " + std::to_string(i));
    });

    t1.join();
    t2.join();

    // 3. 程序结束前释放单例
    delete FileLogger::instance();   // 会触发析构，刷盘并停止线程
    return 0;
}