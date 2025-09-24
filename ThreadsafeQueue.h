/*
    完成一个线程安全的队列容器 
    主要是能够保证在push front pop等操作的时候能够保证数据的一致性

    1.通用：支持任意可复制/可移动类型。->使用模板
    2.阻塞与非阻塞接口并存：既能“阻塞等待直到有数据”，也能“看一眼就返回”。->支持两种取数据的模式(wait_pop  and try_pop)
    3.异常安全：析构、异常抛出不破坏内部状态。->有异常弹出错误信息 并且处理
    4.可关闭：支持“优雅关闭”机制，让所有阻塞的线程能够及时返回，避免死等。
    5.最小化锁竞争：只在真正临界区内持锁；用条件变量而非轮询。
*/

#include <queue>
#include <mutex>
#pragma once
#include <condition_variable>
#include <optional>
#include <chrono>

template <typename T>
class ThreadsafeQueue{
        //提供可在类中修改的量
        mutable std::mutex mtl;
        std::condition_variable cv_;
        std::queue<T> queue_;
        bool closed_{false};
    public:
        ThreadsafeQueue()=default;
        ~ThreadsafeQueue()=default;

        //禁用拷贝构造函数与赋值运算
        ThreadsafeQueue(const ThreadsafeQueue&)=delete;
        ThreadsafeQueue& operator=(const ThreadsafeQueue)=delete;
        ThreadsafeQueue(ThreadsafeQueue&&)=delete;
        ThreadsafeQueue& operator=(ThreadsafeQueue&&)=delete;

        /*-----------------生产者接口-------------------*/
        //push接口的设计 对于普通的比如int doubleg类型的数据 直接拷贝与move差别不大 i因此 都可以
        //而对于vevtor这类容器的加入 他们比较大  如果使用原生的push操作 会引发深度拷贝操作 为了
        //节省内存 因此有必要使用move操作 还有些类型不能够拷贝只能够移动 比如mutex
        void push(const T& value){
            std::lock_guard lg(mtl);
            if(closed_) return;
            queue_.push(value);
            cv.notify_one();
        }
        void push(const T& value){
            //修改数据之前先加锁
            std::lock_guard lg(mtx);
            if(closed_) return;
            queue_.push(std::move(value));
            cv.notify_one();
        }
        //消费者接口:阻塞版本
        T pop(){
            //将front()与pop()操作结合在一起
            //
            std::unique_lock ul(mtl);
            cv.wait(ul,[this]{ return !std::queue_.empty() || closed_;});
            if(closed_)
                throw ClosedException{};
            T value=std::move(queue_.front());
            queue_.pop();
            return value;
        }

        //重载：带超时版
        template <typename Rep,typename Period>
        std::optional<T> pop_for(const std::chrono::duration<Rep,Period>& timeout){
            std::unique_lock ul(mtl);
            if(!cv.wait_for(ul,timeout,[this]{ return !queue_.empty() || closed_;})){
                return std::nullopt;
            }
            if (closed_)    return std::nullopt;
            T value=std::move(queue_.front());
            queue_.pop();
            return value;
        }

        //o消费者接口：非阻塞版
        std::optional<T> try_pop(){
            std::lock_guard lg(mtl);
            if(queue_.empty() || closed_)
                return std::nullopt;
            T value=std::move(queue_.front());
            queue_.pop();
            return value;
        }

        //关闭接口
        void close() noexcept{
            {
            std::lock_guard lg(mtl);
            closed_=true;
            }
            cv_.notify_all();
         }

        //查询接口
        bool empty(){
            //这里之所以需要枷锁  就是因为防止这边刚查询到不是空的 而同步的另一个线程就把数据取走了
            //而当真正需要这个信号的其他量去使用的时候 发现却是空的
            std::lock_guard lg(mtl);
            return queue_.empty();
        }

        size_t size() const{
            std::lock_guard lg(mtl);
            return queue_.size();
        }

        bool is_closed() const noexcept{
            std::lock_guard lg(mtl);
            return closed_;
        }

        //自定义异常
        struct ClosedException: public std::runtime_error{
            ClosedException():std::runtime_error("ThreadsafQueue has been closed"){}
        };
};
