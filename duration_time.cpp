#include <chrono>
#include <iostream>

void do_something(){
    int sum=0;
    for(int i=0;i<5000000;i++)
    {
        sum+=i;
    }
}
int main()
{
    auto start=std::chrono::high_resolution_clock::now();
    do_something();
    auto end=std::chrono::high_resolution_clock::now();
    std::cout<<"do_something() took"<< std::chrono::duration<double>
    (end-start).count()<<std::endl;
    return 0;
}