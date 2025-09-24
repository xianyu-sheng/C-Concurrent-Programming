#include <iostream>
#include <thread>
#include <mutex>

std::mutex mtx;
int counter=0;

void increment(int iterations){
    for(int i=0;i<iterations;i++)
    {

        std::lock_guard<std::mutex> lock(mtx);
        counter++;
    }
}
int main(){
    std::thread t1(increment,10000);
    std::thread t2(increment,10000);

    t1.join();
    t2.join();

    std::cout<<"The final value"<<counter<<std::endl;
    return 0;
}