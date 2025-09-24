/********************************************************************
 *  并行快速排序（期望值启发选主元 + 并行递归）
 *  编译： g++ -std=c++17 -O3 -pthread quickly_sort.cpp -o pqsort
 *******************************************************************/
#include <algorithm>      // sort, iter_swap ...
#include <execution>      // 并行执行策略（C++17）
#include <future>         // async, future
#include <iostream>       // IO
#include <random>         // mt19937, uniform_int_distribution
#include <vector>

//────────────────────────────────────────────────────────────────────
// 经验阈值：当区间长度 < PAR_THRESHOLD 时退化为串行排序
// 可根据 CPU 核心数、缓存大小调优
constexpr size_t PAR_THRESHOLD = 32'768;

//────────────────────────────────────────────────────────────────────
// 线程局部随机数引擎，避免多线程竞争同一把全局锁
static thread_local std::mt19937 rng{std::random_device{}()};

// 工具：在 [0,n) 里随机取一个下标
size_t rand_idx(size_t n) {
    std::uniform_int_distribution<size_t> dist(0, n - 1);
    return dist(rng);
}

//────────────────────────────────────────────────────────────────────
// 期望值启发选主元
//   1. 先随机采样若干元素（约 2*log2(n) 个），计算其平均值作为“期望 pivot”
//   2. 再次在采样里找一个离期望值最近的元素作为真正 pivot
// 目的：让 pivot 大概率落在中间 1/3 区域，降低递归深度
template <typename Iter>
typename std::iterator_traits<Iter>::value_type
pick_pivot(Iter first, Iter last) {
    const size_t n = std::distance(first, last);
    if (n < 64) {
        // 小数组：采样意义不大，直接随机取一个元素
        return *std::next(first, rand_idx(n));
    }

    const size_t samples = 2 * static_cast<size_t>(std::log2(n)) + 2; // 采样个数
    using T = typename std::iterator_traits<Iter>::value_type;

    T sum{};                         // 采样值的累加和
    for (size_t i = 0; i < samples; ++i) {
        T v = *std::next(first, rand_idx(n));
        sum += v;
    }
    T expected = sum / static_cast<T>(samples); // 期望 pivot

    // 再扫一次采样，找最接近 expected 的真实元素
    Iter best = first;
    T    diff = std::abs(*best - expected);
    for (size_t i = 0; i < samples; ++i) {
        Iter it = std::next(first, rand_idx(n));
        T d = std::abs(*it - expected);
        if (d < diff) { diff = d; best = it; }
    }
    return *best;
}

//────────────────────────────────────────────────────────────────────
// 三向切分（Dijkstra 荷兰国旗问题）
// 把 [first, last) 分成三段：
//   [first, lt)   元素 <  pivot
//   [lt, gt)      元素 == pivot
//   [gt, last)    元素 >  pivot
// 返回 pair{ lt , gt } ，即 == pivot 区间的左右端点
template <typename Iter, typename T>
std::pair<Iter, Iter> partition3(Iter first, Iter last, const T& pivot) {
    Iter lt = first;      // 指向 < pivot 区间的右边界
    Iter gt = last;       // 指向 > pivot 区间的左边界（开区间）
    Iter cur = first;     // 当前扫描指针

    // 经典三向切分循环
    while (cur != gt) {
        if (*cur < pivot) {
            std::iter_swap(cur++, lt++);
        } else if (*cur > pivot) {
            std::iter_swap(cur, --gt);
        } else {
            ++cur;
        }
    }
    return {lt, gt};  // 注意 gt 指向最后一个 == pivot 的下一个位置
}

//────────────────────────────────────────────────────────────────────
// 真正的并行快速排序
template <typename Iter>
void parallel_qsort(Iter first, Iter last) {
    const size_t n = std::distance(first, last);
    if (n < 2) return;                 // 空或单元素区间

    // 小区间：直接串行 sort，避免线程开销
    if (n < PAR_THRESHOLD) {
        std::sort(std::execution::seq, first, last);
        return;
    }

    // 1. 选 pivot 并三向切分
    auto pivot = pick_pivot(first, last);
    auto [lt, gt] = partition3(first, last, pivot);

    // 2. 计算左右子区间长度
    size_t left_len  = std::distance(first, lt);
    size_t right_len = std::distance(gt, last);

    // 3. 双路并行递归
    std::future<void> left_task;       // 负责左半边的异步任务
    if (left_len > 0) {
        left_task = std::async(std::launch::async,
                               [=] { parallel_qsort(first, lt); });
    }
    if (right_len > 0) {
        parallel_qsort(gt, last);      // 当前线程继续处理右半边
    }
    if (left_task.valid()) {
        left_task.wait();              // 等待左侧完成
    }
    // 中间 == pivot 的区间天然已排好序，无需处理
}

//────────────────────────────────────────────────────────────────────
// 演示：从标准输入读 n 个整数，并行排序后输出
int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    size_t n;
    if (!(std::cin >> n)) return 0;
    std::vector<int> v(n);
    for (auto& x : v) std::cin >> x;
    //调用并行的快速排序
    parallel_qsort(v.begin(), v.end());
    //输出结果
    for (size_t i = 0; i < v.size(); ++i) {
        std::cout << v[i] << (i + 1 == v.size() ? '\n' : ' ');
    }
    return 0;
}