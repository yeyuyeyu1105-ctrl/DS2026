#ifndef MYSTL_BINARY_HEAP_HPP
#define MYSTL_BINARY_HEAP_HPP

#include "vector.hpp"
#include <functional>
#include <stdexcept>
#include <utility>

namespace mystl {

// ============================================================================
// 完全二叉堆优先级队列 BinaryHeap（默认小顶堆：最小/权重最低的元素在堆顶）
// 为什么完全二叉树可以用普通一维数组 Vector 直接存而不需要左右指针？
// 因为完全二叉树结点严格按从上到下、从左到右紧凑排列，没有任何空洞：
// 对于下标为 index 的结点：
//   - 父结点下标 = (index - 1) / 2
//   - 左孩子下标 = 2 * index + 1
//   - 右孩子下标 = 2 * index + 2
// 这样省去了所有指针内存，在实验二（Huffman 建树）和实验四（堆排序/外排多路归并）中极高效！
// 注：PriorityComp(child, parent) 返回 true 表示 child 优先级更高、应当上浮。
//     默认 std::less<T> 即小顶堆（越小越优先）；传入 std::greater<T> 则变为大顶堆。
// ============================================================================
template <typename T, typename PriorityComp = std::less<T>>
class BinaryHeap {
private:
    Vector<T> heapData;      // 底层存储堆元素的完全二叉树向量
    PriorityComp isHigher;   // 优先级比较器：isHigher(a, b) 为 true 表示 a 应排在 b 上方

    /**
     * @brief 上滤（Percolate Up）：当末尾新插入一个元素时，若比父结点更优先则一路向上交换
     * @param index 开始上滤的下标
     */
    void percolateUp(int index) {
        T candidate = std::move(heapData[index]);
        while (index > 0) {
            int parentIndex = (index - 1) / 2;
            if (!isHigher(candidate, heapData[parentIndex])) {
                break; // 父结点已经更优先，上滤停止
            }
            // 不必每次真的 swap 两次，只需把父结点拉下来，最后一次性把 candidate 放好
            heapData[index] = std::move(heapData[parentIndex]);
            index = parentIndex;
        }
        heapData[index] = std::move(candidate);
    }

    /**
     * @brief 下滤（Percolate Down）：当堆顶元素被替换或移除时，从上往下找合适位置沉降
     * @param index 开始下滤的下标
     */
    void percolateDown(int index) {
        int totalCount = heapData.size();
        T candidate = std::move(heapData[index]);

        while (true) {
            int leftChild = 2 * index + 1;
            if (leftChild >= totalCount) {
                break; // 已到达叶子层
            }
            int rightChild = leftChild + 1;
            // 在左右孩子中挑选出优先级更高的那个来与 candidate 竞争
            int bestChild = leftChild;
            if (rightChild < totalCount && isHigher(heapData[rightChild], heapData[leftChild])) {
                bestChild = rightChild;
            }
            if (!isHigher(heapData[bestChild], candidate)) {
                break; // 两个孩子都不如自己优先，下滤到位
            }
            heapData[index] = std::move(heapData[bestChild]);
            index = bestChild;
        }
        heapData[index] = std::move(candidate);
    }

    /**
     * @brief Floyd 建堆算法（自底向上对所有内部非叶结点做下滤）
     * 为什么自底向上建堆只需 O(n) 时间，而不是逐个 insert 的 O(n log n)？
     * 因为树中一半的结点都是叶子（无需下滤，耗时 0）；1/4 的结点在倒数第二层最多只走 1 步；
     * 越靠近树根需要走的步数越多但结点数呈指数级减少，总工作量级数求和恰好收敛到 O(n)！
     */
    void buildHeapFloyd() {
        for (int i = (heapData.size() / 2) - 1; i >= 0; --i) {
            percolateDown(i);
        }
    }

public:
    /**
     * @brief 默认构造函数，创建空堆
     */
    explicit BinaryHeap(const PriorityComp& comparator = PriorityComp())
        : heapData(), isHigher(comparator) {}

    /**
     * @brief 批量建堆构造函数（使用 Floyd 算法在线性时间内建堆）
     * @param initialItems 初始元素向量
     * @param comparator 优先级比较器
     */
    explicit BinaryHeap(const Vector<T>& initialItems, const PriorityComp& comparator = PriorityComp())
        : heapData(initialItems), isHigher(comparator) {
        buildHeapFloyd();
    }

    /**
     * @brief 获取堆中元素个数
     */
    int size() const {
        return heapData.size();
    }

    /**
     * @brief 判断堆是否为空
     */
    bool empty() const {
        return heapData.empty();
    }

    /**
     * @brief 查看堆顶（优先级最高）的元素，耗时 O(1)
     * @return 堆顶元素常引用
     */
    const T& top() const {
        if (empty()) {
            throw std::underflow_error("BinaryHeap is empty, cannot access top.");
        }
        return heapData[0];
    }

    /**
     * @brief 插入新元素到优先级队列中，耗时 O(log n)
     * @param value 要入队的新元素
     */
    void push(const T& value) {
        heapData.pushBack(value);
        percolateUp(heapData.size() - 1);
    }

    /**
     * @brief 弹出并返回堆顶（优先级最高）的元素，耗时 O(log n)
     * 做法：不能直接删掉 0 号位导致树顶出现空洞，而是把末尾最后一个元素搬到堆顶，
     * 然后让它一路下滤到正确位置即可保持完全二叉树结构。
     * @return 原堆顶元素
     */
    T pop() {
        if (empty()) {
            throw std::underflow_error("BinaryHeap is empty, cannot pop.");
        }
        T topValue = std::move(heapData[0]);
        if (heapData.size() == 1) {
            heapData.popBack();
        } else {
            heapData[0] = std::move(heapData.popBack());
            percolateDown(0);
        }
        return topValue;
    }

    /**
     * @brief 清空堆
     */
    void clear() {
        heapData.clear();
    }
};

} // namespace mystl

#endif // MYSTL_BINARY_HEAP_HPP
