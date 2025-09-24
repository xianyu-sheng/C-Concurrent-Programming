/*
    目标：完成一个简易线程池的编写
    语言:C++  11
    功能：包含工作队列、任务队列、线程池本身、添加任务的接口
*/

//这是包含线程池的定义与实现需要的库
#include <thread>
#include <list>
#include <mutex>
#include <condition_variable>
#include <string>
#include <iostream>
#include <cstdio>
#include <cstring>
#include <functional>   // 如果后续用 std::function
#include <cstdlib>
#include <chrono>
#include <atomic>


class Thread_pool{
private:
    //定义工作对象
    struct  Worker
    {
        std::thread _thread;  //线程id
        bool terminate; //是否需要结束该worker生命的标志
        bool isworking;  //该worker是否在工作
        Thread_pool* pool;  //隶属于的线程池
    }*m_workers;


    //定义任务对象
    struct Task{
        //传入用来处理任务的函数以及函数需要用到的数据  都定义为void 提升通用性
        void (*func)(void *arg);
        void* user_data;
    };

public:
    //公共部分只定义构造函数、析构函数以及供外部人员添加任务的接口
    Thread_pool(int total_worker,int max_tasks);
    ~Thread_pool();
    int push_task(void (*func)(void* user_data),void* arg,int len);
    void wait();

private:
    //供类的内部调用
    bool _addtask(Task* task);
    //回调函数:为了防止在编译的时候系统默认加入*this  因此这里相当于需要套一个壳子，先为了防止系统默认加上*this  先声明一个static函
    //数来转换格式,然后将新的转换后的参数传给_threadLoop  让其能够调用Thread_pool本身的成员
    static void _run(void* arg);
    void _threadLoop(void* arg);
private:
    //定义线程池需要用到的成员变量
    std::list<Task*> Task_queue; //由一堆线程组成的工作队列
    int max_tasks;  //任务队列中的最大任务数
    int total_worker;   //记录创建的worker总数
    std::atomic<int> free_worker{0};    //当前空闲的worker
    std::condition_variable Task_cv; //线程条件等待,新来任务之后唤醒worker
    std::mutex worker_mutex;    //为任务队列枷锁，保证同一时间只有一个worker可以拿到取任务的控制权
};

void Thread_pool::_run(void* arg){
    //先将arg转回原来的类型 以便调用类的内部成员
    Worker* worker=(Worker*) arg;
    worker->pool->_threadLoop(arg);
}


void Thread_pool::_threadLoop(void* arg){
    //先将类型转换回去
    Worker* worker=(Worker*) arg;
    while(true){
        //线程只有两个状态，执行和等待
        //查看任务队列之前，需要先获取锁
        std::unique_lock<std::mutex> lk(worker_mutex);
        while (Task_queue.empty()) {
            if (worker->terminate) break;
            Task_cv.wait(lk, [this,worker]{ return !Task_queue.empty() || worker->terminate; });
        }
        //出来继续处理之前，也先检查一下是否需要结束生命
        if(worker->terminate){
            //解锁并退出循环
            lk.unlock();
            break;
        }
        //执行到这里，说明任务队列中还有任务，同时我们也拿到锁了
        struct Task* task=Task_queue.front();
        Task_queue.pop_front();
        //对任务队列操作结束  lk.unlock()不能再这里使用，因为我们有一种可能是worker并没有取到任务而free_worker就已经-1了
        //这种情况就会导致，原本我们是20个线程  但是可能只干了10个人的活，其他的线程因为线程切换被架空了
        //所以这里干脆就直接交给unique_lock管理就行了
        free_worker.fetch_sub(1, std::memory_order_relaxed);

        worker->isworking=true;
        //执行任务中的func函数
        task->func(task->user_data);
        worker->isworking=false;
        free(task->user_data);
        free(task);
        free_worker.fetch_add(1, std::memory_order_relaxed);
    }
}

//添加任务函数->类内部
bool Thread_pool::_addtask(Task* task){
    std::unique_lock<std::mutex> lk(worker_mutex);
    //如果任务数量已经达到上限
    if(Task_queue.size()>=max_tasks){
        lk.unlock();
        return false;
    }
    //否则就可以尝试加入任务
    Task_queue.push_back(task);
    //唤醒一个线程
    Task_cv.notify_one();
    return true;
}

//面向用户的添加任务函数
int Thread_pool::push_task(void (*func)(void* user_data),void* arg,int len){
    Task* task = (Task*)malloc(sizeof(Task));
    if (!task) {
        std::cerr << "内存分配失败\n";
        return -1;
    }
    memset(task, 0, sizeof(task));
    task->user_data=malloc(len);
    //然后将数据传进去
    memcpy(task->user_data,arg,len);
    task->func=func;
    _addtask(task);

    return 1;
}

//构造函数
Thread_pool::Thread_pool(int workers, int tasks) {
    if (workers < 1 || tasks < 1) {
        perror("Thread_pool initialize error");
    }

    // ★ 关键：把形参写回成员变量
    this->total_worker = workers;
    this->max_tasks    = tasks;

    m_workers = new Worker[total_worker];

    if (!m_workers) {
        perror("create workers failed!\n");
    }

    for (int i = 0; i < total_worker; i++) {
        m_workers[i].pool = this;
        m_workers[i].terminate = false;      // 先设好标志
        m_workers[i].isworking = false;

        // 再启动线程，避免竞态
        try {
            m_workers[i]._thread = std::thread(_run, &m_workers[i]);    //启动线程
        } catch (const std::system_error& e) {
            int ret = e.code().value();
            (void)ret;
        }
    }
    free_worker = total_worker;
}


//析构函数
Thread_pool::~Thread_pool() {
    // 1. 通知所有线程退出
    {
        std::lock_guard<std::mutex> lk(worker_mutex);
        for (int i = 0; i < total_worker; ++i)
        {
            m_workers[i].terminate = true;
        }
        Task_cv.notify_all();
    }
    // 2. 回收线程
    for (int i = 0; i < total_worker; ++i){
        if (m_workers[i]._thread.joinable()){
                m_workers[i]._thread.join();
            }
        }
    //释放空间
    for (auto* t : Task_queue) {
        free(t->user_data);
        free(t);
    }
    Task_queue.clear();
    delete[] m_workers;
}


void Thread_pool::wait(){
    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        std::lock_guard<std::mutex> lk(worker_mutex);
        //应该是确认所worker都是空闲的并且任务队列还为空的时候 在退出
        if (Task_queue.empty() && free_worker.load(std::memory_order_relaxed) == total_worker) break;
    }
}