#ifndef MYSTL_STACK_HPP
#define MYSTL_STACK_HPP

#include "vector.hpp"
#include <stdexcept>

namespace mystl {

// ============================================================================
// 栈模板类 Stack（后进先出 LIFO）
// 为什么直接用 Vector 作为底层容器来实现 Stack？
// 栈只允许在一端（栈顶）进行插入和删除。而 Vector 的尾部插入 pushBack 和尾部删除
// popBack 都不需要移动前面任何元素，均摊时间复杂度恰好是 O(1)，且内存连续缓存友好。
// 这在设计模式上称为“适配器模式”（复用已有容器并限制接口）。
// ============================================================================
template <typename T>
class Stack {
private:
    Vector<T> container; // 底层动态数组，数组末尾即为栈顶

public:
    /**
     * @brief 默认构造函数，创建一个空栈
     */
    Stack() = default;

    /**
     * @brief 获取栈中当前元素个数
     * @return 元素数量
     */
    int size() const {
        return container.size();
    }

    /**
     * @brief 判断栈是否为空
     * @return 为空返回 true，否则返回 false
     */
    bool empty() const {
        return container.empty();
    }

    /**
     * @brief 入栈操作：将新元素压入栈顶
     * @param value 要压入栈顶的值
     */
    void push(const T& value) {
        container.pushBack(value);
    }

    /**
     * @brief 出栈操作：移除并返回栈顶元素
     * @return 原栈顶元素的值
     */
    T pop() {
        if (empty()) {
            throw std::underflow_error("Stack underflow: cannot pop from an empty stack.");
        }
        return container.popBack();
    }

    /**
     * @brief 查看栈顶元素（不出栈，只读或可修改）
     * @return 栈顶元素的引用
     */
    T& top() {
        if (empty()) {
            throw std::underflow_error("Stack is empty: cannot access top.");
        }
        return container.back();
    }

    /**
     * @brief 查看栈顶元素（常引用版本）
     * @return 栈顶元素的常引用
     */
    const T& top() const {
        if (empty()) {
            throw std::underflow_error("Stack is empty: cannot access top.");
        }
        return container.back();
    }

    /**
     * @brief 清空栈中全部元素
     */
    void clear() {
        container.clear();
    }
};

} // namespace mystl

#endif // MYSTL_STACK_HPP
