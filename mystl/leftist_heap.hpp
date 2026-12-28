#ifndef MYSTL_LEFTIST_HEAP_HPP
#define MYSTL_LEFTIST_HEAP_HPP

#include <functional>
#include <stdexcept>
#include <utility>

namespace mystl {

// ============================================================================
// 左式堆优先级队列 LeftistHeap（支持 O(log n) 快速合并两个堆！）
// 为什么已经有了数组实现的完全二叉堆，还要学习链式的左式堆？
// 完全二叉堆虽然省空间，但如果要把两个各自有 n 个元素的堆合并成一个，必须重跑建堆，
// 耗时 O(n)。左式堆引入了“零路径长（NPL，某结点到最近空外部结点的最短距离）”，
// 并规定“每个结点的左孩子 NPL >= 右孩子 NPL”。这使得树的右侧脊柱极短（最多只有
// O(log n) 个结点！）。合并两个左式堆时，我们只需要沿着右侧脊柱递归合并，就能在
// O(log n) 时间内完成合并！
// ============================================================================
template <typename T, typename PriorityComp = std::less<T>>
class LeftistHeap {
private:
    struct LeftistNode {
        T data;
        LeftistNode* leftChild;
        LeftistNode* rightChild;
        int npl; // Null Path Length：空路径长（单个叶子结点 NPL 为 1，空指针 NPL 为 0）

        explicit LeftistNode(const T& value)
            : data(value), leftChild(nullptr), rightChild(nullptr), npl(1) {}
    };

    LeftistNode* rootNode;   // 堆顶根结点指针
    int elemCount;           // 元素总数
    PriorityComp isHigher;   // 优先级比较器（默认 std::less<T>，即小顶堆）

    /**
     * @brief 获取结点的零路径长（空指针 NPL 约定为 0）
     */
    static int getNpl(const LeftistNode* node) {
        return (node != nullptr) ? node->npl : 0;
    }

    /**
     * @brief 递归释放左式堆结点内存
     */
    void releaseSubtree(LeftistNode* currentNode) {
        if (currentNode == nullptr) {
            return;
        }
        releaseSubtree(currentNode->leftChild);
        releaseSubtree(currentNode->rightChild);
        delete currentNode;
    }

    /**
     * @brief 递归深拷贝左式堆
     */
    LeftistNode* cloneSubtree(const LeftistNode* sourceNode) {
        if (sourceNode == nullptr) {
            return nullptr;
        }
        LeftistNode* newNode = new LeftistNode(sourceNode->data);
        newNode->npl = sourceNode->npl;
        newNode->leftChild = cloneSubtree(sourceNode->leftChild);
        newNode->rightChild = cloneSubtree(sourceNode->rightChild);
        return newNode;
    }

    /**
     * @brief 核心合并算法：将两棵左式堆树根 heapA 和 heapB 合并为一棵新的左式堆
     * 步骤：
     * 1. 确保 heapA 的根优先级更高（否则交换 A、B）。
     * 2. 把 heapA 的右子树与 heapB 递归合并，作为 heapA 新的右子树。
     * 3. 检查是否满足“左偏性质”（left.npl >= right.npl），若右孩子更胖就左右交换！
     * 4. 更新 heapA 的 npl = 1 + right.npl。
     */
    LeftistNode* mergeNodes(LeftistNode* heapA, LeftistNode* heapB) {
        if (heapA == nullptr) {
            return heapB;
        }
        if (heapB == nullptr) {
            return heapA;
        }
        // 让优先级更高（例如值更小）的那一棵作为根 heapA
        if (isHigher(heapB->data, heapA->data)) {
            std::swap(heapA, heapB);
        }
        heapA->rightChild = mergeNodes(heapA->rightChild, heapB);

        // 维护左倾性：如果左边比右边“短”（NPL 更小），直接交换左右孩子指针
        if (getNpl(heapA->leftChild) < getNpl(heapA->rightChild)) {
            std::swap(heapA->leftChild, heapA->rightChild);
        }
        heapA->npl = getNpl(heapA->rightChild) + 1;
        return heapA;
    }

public:
    /**
     * @brief 默认构造函数，创建空左式堆
     */
    explicit LeftistHeap(const PriorityComp& comparator = PriorityComp())
        : rootNode(nullptr), elemCount(0), isHigher(comparator) {}

    /**
     * @brief 拷贝构造函数
     */
    LeftistHeap(const LeftistHeap& other)
        : rootNode(cloneSubtree(other.rootNode)),
          elemCount(other.elemCount),
          isHigher(other.isHigher) {}

    /**
     * @brief 拷贝赋值运算符
     */
    LeftistHeap& operator=(const LeftistHeap& other) {
        if (this == &other) {
            return *this;
        }
        releaseSubtree(rootNode);
        rootNode = cloneSubtree(other.rootNode);
        elemCount = other.elemCount;
        isHigher = other.isHigher;
        return *this;
    }

    /**
     * @brief 析构函数
     */
    ~LeftistHeap() {
        releaseSubtree(rootNode);
    }

    /**
     * @brief 获取当前元素个数
     */
    int size() const {
        return elemCount;
    }

    /**
     * @brief 判断是否为空
     */
    bool empty() const {
        return elemCount == 0;
    }

    /**
     * @brief 查看堆顶元素，耗时 O(1)
     */
    const T& top() const {
        if (empty()) {
            throw std::underflow_error("LeftistHeap is empty, cannot access top.");
        }
        return rootNode->data;
    }

    /**
     * @brief 将另一个左式堆 otherHeap 合并进当前堆（otherHeap 会被清空，耗时 O(log n)）
     * @param otherHeap 要被并入的另一个左式堆
     */
    void mergeWith(LeftistHeap& otherHeap) {
        if (this == &otherHeap) {
            return;
        }
        rootNode = mergeNodes(rootNode, otherHeap.rootNode);
        elemCount += otherHeap.elemCount;
        otherHeap.rootNode = nullptr;
        otherHeap.elemCount = 0;
    }

    /**
     * @brief 插入新元素（视为合并一个单结点左式堆），耗时 O(log n)
     * @param value 要插入的元素
     */
    void push(const T& value) {
        LeftistNode* singleNode = new LeftistNode(value);
        rootNode = mergeNodes(rootNode, singleNode);
        ++elemCount;
    }

    /**
     * @brief 弹出并返回堆顶元素（摘除根后合并其左右子堆），耗时 O(log n)
     * @return 原堆顶元素
     */
    T pop() {
        if (empty()) {
            throw std::underflow_error("LeftistHeap is empty, cannot pop.");
        }
        LeftistNode* oldRoot = rootNode;
        T topValue = oldRoot->data;
        rootNode = mergeNodes(oldRoot->leftChild, oldRoot->rightChild);
        delete oldRoot;
        --elemCount;
        return topValue;
    }

    /**
     * @brief 清空堆
     */
    void clear() {
        releaseSubtree(rootNode);
        rootNode = nullptr;
        elemCount = 0;
    }
};

} // namespace mystl

#endif // MYSTL_LEFTIST_HEAP_HPP
