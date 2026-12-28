#ifndef MYSTL_QUEUE_HPP
#define MYSTL_QUEUE_HPP

#include "list.hpp"
#include <stdexcept>

namespace mystl {

// ============================================================================
// 队列模板类 Queue（先进先出 FIFO）
// 为什么用双向链表 List 而不用普通 Vector 来实现 Queue？
// 因为队列需要“队尾入队、队头出队”。如果用普通 Vector，每次从队头（下标 0）删除
// 元素都要把后面所有元素往前挪一位，耗时 O(n)；而双向链表在头部删除和尾部插入
// 都是严格的 O(1) 操作。
// ============================================================================
template <typename T>
class Queue {
private:
    List<T> container; // 底层双向链表：表头作为队头，表尾作为队尾

public:
    /**
     * @brief 默认构造函数，创建空队列
     */
    Queue() = default;

    /**
     * @brief 获取队列中的元素个数
     * @return 元素数量
     */
    int size() const {
        return container.size();
    }

    /**
     * @brief 判断队列是否为空
     * @return 为空返回 true，否则返回 false
     */
    bool empty() const {
        return container.empty();
    }

    /**
     * @brief 入队操作：将新元素添加到队尾，耗时 O(1)
     * @param value 要入队的值
     */
    void enqueue(const T& value) {
        container.pushBack(value);
    }

    /**
     * @brief 出队操作：移除并返回队头元素，耗时 O(1)
     * @return 原队头元素的值
     */
    T dequeue() {
        if (empty()) {
            throw std::underflow_error("Queue underflow: cannot dequeue from an empty queue.");
        }
        return container.popFront();
    }

    /**
     * @brief 查看队头元素（不出队）
     * @return 队头元素引用
     */
    T& front() {
        if (empty()) {
            throw std::underflow_error("Queue is empty: cannot access front.");
        }
        return container.front();
    }

    /**
     * @brief 查看队头元素（常引用版本）
     * @return 队头元素常引用
     */
    const T& front() const {
        if (empty()) {
            throw std::underflow_error("Queue is empty: cannot access front.");
        }
        return container.front();
    }

    /**
     * @brief 清空队列中的所有元素
     */
    void clear() {
        container.clear();
    }
};

} // namespace mystl

#endif // MYSTL_QUEUE_HPP
