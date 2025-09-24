#include "threadpool.hpp"
#include <chrono>
#include <thread>

void testFun(void* arg) {
    int val = *(int*)arg;
    printf("i = %d\n", val);
}

int main() {
    Thread_pool pool(5, 10);
    puts("线程池初始化成功");

    for (int i = 0; i < 100; ++i) {
        int* p = (int*)malloc(sizeof(int));
        *p = i;
        pool.push_task(testFun, p, sizeof(int));
    }

    /* 关键：让主线程别提前跑路 */
    pool.wait();            
    std::cout<<"正常退出……"<<std::endl;
    return 0;
}