#ifndef MYSTL_LIST_HPP
#define MYSTL_LIST_HPP

#include <stdexcept>

namespace mystl {

// ============================================================================
// 双向链表结点结构体 ListNode
// ============================================================================
template <typename T>
struct ListNode {
    T data;              // 结点保存的数据
    ListNode* prevNode;  // 指向前驱结点的指针
    ListNode* nextNode;  // 指向后继结点的指针

    /**
     * @brief 构造一个链表结点
     * @param value 结点数据
     * @param prev 前驱指针
     * @param next 后继指针
     */
    explicit ListNode(const T& value = T(), ListNode* prev = nullptr, ListNode* next = nullptr)
        : data(value), prevNode(prev), nextNode(next) {}
};

// ============================================================================
// 双向链表模板类 List（带头尾哨兵结点）
// 为什么要引入 headSentinel 和 tailSentinel 两个哨兵结点？
// 如果不用哨兵，每次在链表头部插入、尾部插入或删除最后一个结点时，都要单独写
// if (head == nullptr) 的特判代码，极易出错。引入两个不存有效数据的“守门员”后，
// 所有有效结点的前驱和后继指针永远非空，插入和删除的逻辑完全统一！
// ============================================================================
template <typename T>
class List {
private:
    int elemSize;                // 有效数据结点个数
    ListNode<T>* headSentinel;   // 头哨兵结点（位于首元素之前）
    ListNode<T>* tailSentinel;   // 尾哨兵结点（位于尾元素之后）

    /**
     * @brief 初始化头尾哨兵并互连，构成空链表骨架
     */
    void initSentinels() {
        headSentinel = new ListNode<T>();
        tailSentinel = new ListNode<T>();
        headSentinel->nextNode = tailSentinel;
        tailSentinel->prevNode = headSentinel;
        elemSize = 0;
    }

public:
    /**
     * @brief 默认构造函数，创建空链表
     */
    List() {
        initSentinels();
    }

    /**
     * @brief 拷贝构造函数，深拷贝所有有效结点
     * @param other 源链表
     */
    List(const List& other) {
        initSentinels();
        for (ListNode<T>* cursor = other.firstNode(); cursor != other.tailSentinel; cursor = cursor->nextNode) {
            pushBack(cursor->data);
        }
    }

    /**
     * @brief 拷贝赋值运算符
     * @param other 源链表
     * @return 当前链表引用
     */
    List& operator=(const List& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        for (ListNode<T>* cursor = other.firstNode(); cursor != other.tailSentinel; cursor = cursor->nextNode) {
            pushBack(cursor->data);
        }
        return *this;
    }

    /**
     * @brief 析构函数，先释放所有有效结点，再释放两个哨兵结点
     */
    ~List() {
        clear();
        delete headSentinel;
        delete tailSentinel;
    }

    /**
     * @brief 返回有效元素个数
     * @return 元素数量
     */
    int size() const {
        return elemSize;
    }

    /**
     * @brief 判断链表是否为空
     * @return 为空返回 true，否则返回 false
     */
    bool empty() const {
        return elemSize == 0;
    }

    /**
     * @brief 获取首个有效结点的指针（空表时等于 tailSentinel）
     * @return 首结点指针
     */
    ListNode<T>* firstNode() const {
        return headSentinel->nextNode;
    }

    /**
     * @brief 获取最后一个有效结点的指针（空表时等于 headSentinel）
     * @return 尾结点指针
     */
    ListNode<T>* lastNode() const {
        return tailSentinel->prevNode;
    }

    /**
     * @brief 获取尾哨兵位置，作为遍历结束边界
     * @return 尾哨兵指针
     */
    ListNode<T>* endSentinel() const {
        return tailSentinel;
    }

    /**
     * @brief 读取首元素数据
     * @return 首元素引用
     */
    T& front() {
        if (empty()) {
            throw std::out_of_range("List is empty, cannot access front.");
        }
        return headSentinel->nextNode->data;
    }

    /**
     * @brief 读取首元素数据（只读）
     * @return 首元素常引用
     */
    const T& front() const {
        if (empty()) {
            throw std::out_of_range("List is empty, cannot access front.");
        }
        return headSentinel->nextNode->data;
    }

    /**
     * @brief 读取尾元素数据
     * @return 尾元素引用
     */
    T& back() {
        if (empty()) {
            throw std::out_of_range("List is empty, cannot access back.");
        }
        return tailSentinel->prevNode->data;
    }

    /**
     * @brief 在指定结点 targetNode 之前插入新结点，耗时 O(1)
     * 四步接链顺序非常关键：先让新结点连好左右邻居，再让原邻居改指新结点，防止断链。
     * @param targetNode 目标位置结点指针
     * @param value 要插入的数据
     * @return 新插入结点的指针
     */
    ListNode<T>* insertBefore(ListNode<T>* targetNode, const T& value) {
        if (targetNode == nullptr || targetNode == headSentinel) {
            throw std::invalid_argument("Invalid target node for insertBefore.");
        }
        ListNode<T>* newNode = new ListNode<T>(value, targetNode->prevNode, targetNode);
        targetNode->prevNode->nextNode = newNode;
        targetNode->prevNode = newNode;
        ++elemSize;
        return newNode;
    }

    /**
     * @brief 在指定结点 targetNode 之后插入新结点，耗时 O(1)
     * @param targetNode 目标位置结点指针
     * @param value 要插入的数据
     * @return 新插入结点的指针
     */
    ListNode<T>* insertAfter(ListNode<T>* targetNode, const T& value) {
        if (targetNode == nullptr || targetNode == tailSentinel) {
            throw std::invalid_argument("Invalid target node for insertAfter.");
        }
        ListNode<T>* newNode = new ListNode<T>(value, targetNode, targetNode->nextNode);
        targetNode->nextNode->prevNode = newNode;
        targetNode->nextNode = newNode;
        ++elemSize;
        return newNode;
    }

    /**
     * @brief 在链表头部插入元素，耗时 O(1)
     * @param value 要插入的值
     * @return 新插入结点的指针
     */
    ListNode<T>* pushFront(const T& value) {
        return insertAfter(headSentinel, value);
    }

    /**
     * @brief 在链表尾部插入元素，耗时 O(1)
     * @param value 要插入的值
     * @return 新插入结点的指针
     */
    ListNode<T>* pushBack(const T& value) {
        return insertBefore(tailSentinel, value);
    }

    /**
     * @brief 删除指定结点并释放其内存，耗时 O(1)
     * @param targetNode 要删除的有效结点指针
     * @return 被删除结点中原本保存的值
     */
    T remove(ListNode<T>* targetNode) {
        if (targetNode == nullptr || targetNode == headSentinel || targetNode == tailSentinel) {
            throw std::invalid_argument("Cannot remove null or sentinel node.");
        }
        T removedValue = targetNode->data;
        // 让前后邻居直接牵手，绕过 targetNode
        targetNode->prevNode->nextNode = targetNode->nextNode;
        targetNode->nextNode->prevNode = targetNode->prevNode;
        delete targetNode;
        --elemSize;
        return removedValue;
    }

    /**
     * @brief 删除并返回表头元素
     * @return 原表头元素
     */
    T popFront() {
        if (empty()) {
            throw std::out_of_range("List is empty, cannot popFront.");
        }
        return remove(headSentinel->nextNode);
    }

    /**
     * @brief 删除并返回表尾元素
     * @return 原表尾元素
     */
    T popBack() {
        if (empty()) {
            throw std::out_of_range("List is empty, cannot popBack.");
        }
        return remove(tailSentinel->prevNode);
    }

    /**
     * @brief 在链表中查找值等于 target 的第一个结点
     * @param target 目标值
     * @return 找到返回结点指针，未找到返回 nullptr
     */
    ListNode<T>* find(const T& target) const {
        for (ListNode<T>* cursor = firstNode(); cursor != tailSentinel; cursor = cursor->nextNode) {
            if (cursor->data == target) {
                return cursor;
            }
        }
        return nullptr;
    }

    /**
     * @brief 清空所有有效结点（保留哨兵，链表仍可继续复用）
     */
    void clear() {
        while (!empty()) {
            popFront();
        }
    }
};

} // namespace mystl

#endif // MYSTL_LIST_HPP
