#include <iostream>
#include <thread>
//用于获取当前线程的ID
std::thread::id main_thread_id=std::this_thread::get_id(); 
void do_main_thread_work(){
    std::cout<<"Main thread Id..."<<std::endl;
}
void do_other_thread_work()
{
    std::cout<<"Other thread Id:"<<std::this_thread::get_id()<<std::endl;

}
void some_core_part_of_algorithm(){
    std::cout<<"当前线程:"<<std::this_thread::get_id()<<std::endl;
    //检查当前线程是否为主线程
    if(std::this_thread::get_id()==main_thread_id){
        do_main_thread_work();
    }
    else
        do_other_thread_work();
}
int main(){
    std::cout<<"main thread id"<<std::this_thread::get_id()<<std::endl;
    some_core_part_of_algorithm();
    //创建一个新线程来执行其他工作
    std::thread new_thread([&](){
        some_core_part_of_algorithm();
    });
    new_thread.join();
    return 0;
}