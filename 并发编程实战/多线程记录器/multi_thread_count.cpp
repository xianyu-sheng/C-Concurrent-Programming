#include "FileLogger.h"

//将类级别的静态成员变量初始化
FileLogger* FileLogger::instance_=nullptr;
void FileLogger::initialize(const char* filepath) {
    if (!instance_) instance_ = new FileLogger(filepath);
}
void FileLogger::writeTofile(){
    //循环的从deque中取出消息并写入文件
    for(;;){
        std::string message;
        while(messages.empty()){
            //如果此时消息队列为空那么就等待一会儿 然后在继续访问 
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        //代码运行到这里说明消息队列不为空
        //获取锁
        mutex_.lock();
        //然后开始取数据
        message=messages.front();
        messages.pop_front();
        mutex_.unlock();

        //将消息写入文件
        fout<<message<<std::endl<<std::flush;
    }
}
FileLogger::~FileLogger() {
    stop();
    if (writerThread.joinable()) writerThread.join();
    fout.close();
}

void FileLogger::stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopFlag = true;
    }   // 通知线程
}

//创建对象时 就在构造函数中开启后台线程  不断的循环检测队列中是否有数据
FileLogger::FileLogger(const char* filepath){
    fout.open(filepath);
    std::thread t(&FileLogger::writeTofile,this);
    writerThread=std::move(t);
}
void FileLogger::log(const std::string& message){
    //获取锁
    std::lock_guard<std::mutex> lock(mutex_);
    messages.push_back(message);
}
FileLogger* FileLogger::instance() {
    return instance_;
}