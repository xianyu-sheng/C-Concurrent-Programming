#include <iostream>
#include <thread>
#include <vector>
#include <numeric>

//本程序目标：实现一个简单的并行累加器
template<typename Iterator, typename T>
T parallel_accumulate(Iterator first, Iterator last, T init) {
    //计算范围的长度
    auto length = std::distance(first, last);
    if (length <= 0) return init;   // 如果范围为空，直接返回初始值
    //否则，我们就给出最小的分段长度
    int min_per_thread =25;
    //计算需要的线程数 其实就是一个向上取整的除法
    int max_threads = (length + min_per_thread - 1) / min_per_thread;
    //计算最大的线程数
    max_threads = std::min((std::thread::hardware_concurrency() == 0 ? 2 : std::thread::hardware_concurrency()), static_cast<unsigned int>(max_threads));
    //计算每个线程的工作范围
    int block_size = length / max_threads;
    //创建线程数组 因为如果最后数组中还剩一点数据没有处理完  可以使用当前的主线程来处理
    std::vector<std::thread> threads(max_threads-1);
    //创建结果数组
    std::vector<T> results(max_threads);
    //启动线程
    Iterator block_start = first;
    for (int i = 0; i < max_threads - 1; ++i) {
        Iterator block_end = block_start;
        std::advance(block_end, block_size);
        threads[i] = std::thread([block_start, block_end, &results, init, i]() {
            results[i] = std::accumulate(block_start, block_end, init);
        });
        block_start = block_end; 
    }
    //处理最后一个线程
    results[max_threads - 1] = std::accumulate(block_start, last, init);
    //等待所有线程完成
    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }
    //打印线程数与最终结果
    std::cout << "NUmber of threads used:" << max_threads << std::endl;
    std::cout << "Final result:" << std::accumulate(results.begin(), results.end(), init) << std::endl;
    return std::accumulate(results.begin(), results.end(), init);
}
int main(){
    std::vector<int> data(1000,1);
    int result = parallel_accumulate(data.begin(), data.end(), 0);
    return 0;
}