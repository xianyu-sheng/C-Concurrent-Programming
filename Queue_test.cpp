#include "ThreadsafeQueue.h"
#include <iostream>
#include <thread>
#include <vector>

int main() {
    ThreadsafeQueue<int> q;

    constexpr int PRODUCERS = 3;
    constexpr int CONSUMERS = 4;
    constexpr int ITEMS_PER_PRODUCER = 5;

    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;

    /* 生产者 */
    for (int i = 0; i < PRODUCERS; ++i) {
        producers.emplace_back([&q, i] {
            for (int j = 0; j < ITEMS_PER_PRODUCER; ++j) {
                q.push(i * 100 + j);
            }
        });
    }

    /* 消费者 */
    for (int i = 0; i < CONSUMERS; ++i) {
        consumers.emplace_back([&q, i] {
            try {
                while (true) {
                    int value = q.pop();
                    std::cout << "Consumer " << i << " got " << value << '\n';
                }
            } catch (const ThreadsafeQueue<int>::ClosedException&){
                std::cout << "Consumer " << i << " exiting...\n";
            }
        });
    }

    /* 等待生产者完成 */
    for (auto& t : producers) t.join();

    /* 关闭队列，唤醒所有等待的消费者 */
    q.close();

    /* 等待消费者完成 */
    for (auto& t : consumers) t.join();

    return 0;
}