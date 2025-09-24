#include <iostream>
#include <thread>
#include <stdexcept>
//本程序目标 自己写一个自动管理线程资源的 RAII 类
class scoped_thread{
    private:
        std::thread t;//创建线程
    public:
        //构造函数 接收一个线程对象
        explicit scoped_thread(std::thread t_):t(std::move(t_)){
            if(!t.joinable()){
                throw std::logic_error("No thread");
            }
        }
        ~scoped_thread(){
            t.join();//在析构时自动调用 join
        }
        scoped_thread(const scoped_thread&) = delete; //禁止拷贝构造
        scoped_thread& operator=(const scoped_thread&) = delete; //禁止拷贝赋
};
void thread_function(int& value){
    //接收参数 并打印
    for(int i=0;i<100;i++){
        std::cout<<"value is:"<<value<<std::endl;
        value++;
    }
}
int main(){
    int local_value=1;
    std::thread t(thread_function, std::ref(local_value));
    //使用 RAII 类来管理线程资源
    scoped_thread st(std::move(t)); //将线程对象传递给 RAII 类
    // RAII 类会在析构时自动调用 join
    // t.join(); //不需要手动调用 join
    std::cout<<"Final value:"<<local_value<<std::endl;
    // RAII 类的析构函数会自动释放线程资源
    // 当 RAII 类对象 st 离开作用域时，线程资源会被释放
    // 因为 RAII 类的析构函数中调用了 t.join()
    // 所以不需要手动调用 t.join()
    // RAII 类的设计确保了线程资源的正确释放
    // 这就是 RAII 的好处：自动管理资源，避免内存泄漏
    return 0;
}