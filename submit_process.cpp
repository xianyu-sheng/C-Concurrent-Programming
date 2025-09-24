#include <iostream>
#include <thread>
//想要写一个线程传递参数的例子
void thread_function(int& value){
    //接收参数 并打印
    for(int i=0;i<100;i++){
        std::cout<<"value is:"<<value<<std::endl;
        value++;
    }
}
int main(){
    // 创建一个本地的int变量 然后传递给线程
    int local_value=1;
    //创建线程并且传递参数  使用std::ref来传递引用
    std::thread t(thread_function,std::ref(local_value));
    //等待线程结束
    t.join();
    std::cout<<"Final value:"<<local_value<<std::endl;
    return 0;
}