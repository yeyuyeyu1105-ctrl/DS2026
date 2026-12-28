#ifndef MYSTL_BINTREE_HPP
#define MYSTL_BINTREE_HPP

#include "queue.hpp"
#include "stack.hpp"
#include <algorithm>
#include <stdexcept>

namespace mystl {

// ============================================================================
// 二叉树结点结构体 BinNode
// ============================================================================
template <typename T>
struct BinNode {
    T data;              // 结点存储的数据
    BinNode* parentNode; // 父结点指针（根结点的父指针为 nullptr）
    BinNode* leftChild;  // 左孩子指针
    BinNode* rightChild; // 右孩子指针
    int height;          // 以当前结点为根的子树高度（单结点高度记为 0，空树为 -1）

    /**
     * @brief 构造一个二叉树结点
     * @param value 结点数据
     * @param parent 父结点指针
     * @param left 左孩子指针
     * @param right 右孩子指针
     * @param initialHeight 初始高度
     */
    explicit BinNode(const T& value = T(),
                     BinNode* parent = nullptr,
                     BinNode* left = nullptr,
                     BinNode* right = nullptr,
                     int initialHeight = 0)
        : data(value),
          parentNode(parent),
          leftChild(left),
          rightChild(right),
          height(initialHeight) {}

    /**
     * @brief 判断当前结点是否为叶子结点（左右孩子均为空）
     * @return 是叶子返回 true，否则返回 false
     */
    bool isLeaf() const {
        return leftChild == nullptr && rightChild == nullptr;
    }

    /**
     * @brief 重新计算并更新当前结点的高度
     * 高度定义：1 + max(左子树高度, 右子树高度)，空子树高度记为 -1。
     */
    void updateHeight() {
        int leftHeight = (leftChild != nullptr) ? leftChild->height : -1;
        int rightHeight = (rightChild != nullptr) ? rightChild->height : -1;
        height = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
    }
};

// ============================================================================
// 二叉树模板类 BinTree
// 支撑实验二（Huffman 树合并与遍历）以及各类高级搜索树的基础结构。
// ============================================================================
template <typename T>
class BinTree {
private:
    int nodeCount;       // 树中总结点数
    BinNode<T>* rootNode; // 根结点指针

    /**
     * @brief 递归释放以 currentNode 为根的整棵子树内存（后序释放）
     * 为什么必须用后序遍历（先释放左右孩子，最后释放自己）？
     * 因为如果先把父结点 delete 掉，就找不到它的 leftChild 和 rightChild 指针了，
     * 会造成内存泄漏！
     * @param currentNode 当前子树的根结点
     */
    void releaseSubtree(BinNode<T>* currentNode) {
        if (currentNode == nullptr) {
            return;
        }
        releaseSubtree(currentNode->leftChild);
        releaseSubtree(currentNode->rightChild);
        delete currentNode;
    }

    /**
     * @brief 递归深拷贝一棵子树
     * @param sourceNode 源子树根结点
     * @param parent 拷贝后新结点的父指针
     * @return 拷贝生成的新子树根结点
     */
    BinNode<T>* cloneSubtree(const BinNode<T>* sourceNode, BinNode<T>* parent) {
        if (sourceNode == nullptr) {
            return nullptr;
        }
        BinNode<T>* newNode = new BinNode<T>(sourceNode->data, parent, nullptr, nullptr, sourceNode->height);
        newNode->leftChild = cloneSubtree(sourceNode->leftChild, newNode);
        newNode->rightChild = cloneSubtree(sourceNode->rightChild, newNode);
        return newNode;
    }

    /**
     * @brief 从 targetNode 开始一路向上更新所有祖先结点的高度
     * 当某个局部插入新孩子后，只有它到树根路径上的祖先高度可能发生变化，
     * 不需要整棵树重新计算。
     * @param targetNode 发生结构变化的起始结点
     */
    void updateHeightAbove(BinNode<T>* targetNode) {
        while (targetNode != nullptr) {
            int oldHeight = targetNode->height;
            targetNode->updateHeight();
            // 如果某个祖先高度没有变，那么更高的祖先高度也一定不会变，可以提前结束
            if (targetNode->height == oldHeight) {
                break;
            }
            targetNode = targetNode->parentNode;
        }
    }

    /**
     * @brief 计算以 currentNode 为根的子树结点总数
     * @param currentNode 子树根结点
     * @return 结点数量
     */
    int countSubtreeNodes(const BinNode<T>* currentNode) const {
        if (currentNode == nullptr) {
            return 0;
        }
        return 1 + countSubtreeNodes(currentNode->leftChild) + countSubtreeNodes(currentNode->rightChild);
    }

    template <typename Visitor>
    void preOrderHelper(BinNode<T>* currentNode, Visitor visit) const {
        if (currentNode == nullptr) {
            return;
        }
        visit(currentNode->data);
        preOrderHelper(currentNode->leftChild, visit);
        preOrderHelper(currentNode->rightChild, visit);
    }

    template <typename Visitor>
    void inOrderHelper(BinNode<T>* currentNode, Visitor visit) const {
        if (currentNode == nullptr) {
            return;
        }
        inOrderHelper(currentNode->leftChild, visit);
        visit(currentNode->data);
        inOrderHelper(currentNode->rightChild, visit);
    }

    template <typename Visitor>
    void postOrderHelper(BinNode<T>* currentNode, Visitor visit) const {
        if (currentNode == nullptr) {
            return;
        }
        postOrderHelper(currentNode->leftChild, visit);
        postOrderHelper(currentNode->rightChild, visit);
        visit(currentNode->data);
    }

public:
    /**
     * @brief 默认构造函数，创建空二叉树
     */
    BinTree() : nodeCount(0), rootNode(nullptr) {}

    /**
     * @brief 拷贝构造函数（深拷贝整棵树）
     * @param other 源二叉树
     */
    BinTree(const BinTree& other) : nodeCount(other.nodeCount), rootNode(nullptr) {
        rootNode = cloneSubtree(other.rootNode, nullptr);
    }

    /**
     * @brief 拷贝赋值运算符
     * @param other 源二叉树
     * @return 当前二叉树引用
     */
    BinTree& operator=(const BinTree& other) {
        if (this == &other) {
            return *this;
        }
        releaseSubtree(rootNode);
        rootNode = cloneSubtree(other.rootNode, nullptr);
        nodeCount = other.nodeCount;
        return *this;
    }

    /**
     * @brief 析构函数，释放整棵树所有结点
     */
    ~BinTree() {
        releaseSubtree(rootNode);
    }

    /**
     * @brief 获取结点总数
     * @return 结点数量
     */
    int size() const {
        return nodeCount;
    }

    /**
     * @brief 判断是否为空树
     * @return 为空返回 true，否则返回 false
     */
    bool empty() const {
        return rootNode == nullptr;
    }

    /**
     * @brief 获取根结点指针
     * @return 根结点指针
     */
    BinNode<T>* root() const {
        return rootNode;
    }

    /**
     * @brief 将 value 作为空树的根结点插入
     * @param value 根结点数据
     * @return 新根结点指针
     */
    BinNode<T>* insertAsRoot(const T& value) {
        if (rootNode != nullptr) {
            throw std::logic_error("Root already exists.");
        }
        nodeCount = 1;
        rootNode = new BinNode<T>(value);
        return rootNode;
    }

    /**
     * @brief 为 parent 插入左孩子
     * @param parent 目标父结点指针
     * @param value 左孩子数据
     * @return 新创建的左孩子指针
     */
    BinNode<T>* insertAsLeft(BinNode<T>* parent, const T& value) {
        if (parent == nullptr || parent->leftChild != nullptr) {
            throw std::invalid_argument("Invalid parent or left child already exists.");
        }
        ++nodeCount;
        parent->leftChild = new BinNode<T>(value, parent);
        updateHeightAbove(parent);
        return parent->leftChild;
    }

    /**
     * @brief 为 parent 插入右孩子
     * @param parent 目标父结点指针
     * @param value 右孩子数据
     * @return 新创建的右孩子指针
     */
    BinNode<T>* insertAsRight(BinNode<T>* parent, const T& value) {
        if (parent == nullptr || parent->rightChild != nullptr) {
            throw std::invalid_argument("Invalid parent or right child already exists.");
        }
        ++nodeCount;
        parent->rightChild = new BinNode<T>(value, parent);
        updateHeightAbove(parent);
        return parent->rightChild;
    }

    /**
     * @brief 将另一棵二叉树 subtree 整体接入为 parent 的左子树（原树将被置空，所有权转移）
     * 为什么采用所有权转移而不是拷贝？
     * 在实验二构建 Huffman 树时，每轮需要把两棵子树合并为一棵新树。直接“接管指针”
     * 只需 O(1) 时间，避免反复拷贝整棵子树带来的性能开销。
     * @param parent 目标父结点
     * @param subtree 要接入的子树（接入后会被清空）
     * @return parent 指针
     */
    BinNode<T>* attachLeftSubtree(BinNode<T>* parent, BinTree<T>& subtree) {
        if (parent == nullptr || parent->leftChild != nullptr) {
            throw std::invalid_argument("Cannot attach left subtree: parent invalid or occupied.");
        }
        if (subtree.rootNode != nullptr) {
            parent->leftChild = subtree.rootNode;
            subtree.rootNode->parentNode = parent;
            nodeCount += subtree.nodeCount;
            updateHeightAbove(parent);
            subtree.rootNode = nullptr;
            subtree.nodeCount = 0;
        }
        return parent;
    }

    /**
     * @brief 将另一棵二叉树 subtree 整体接入为 parent 的右子树（原树将被置空）
     * @param parent 目标父结点
     * @param subtree 要接入的子树
     * @return parent 指针
     */
    BinNode<T>* attachRightSubtree(BinNode<T>* parent, BinTree<T>& subtree) {
        if (parent == nullptr || parent->rightChild != nullptr) {
            throw std::invalid_argument("Cannot attach right subtree: parent invalid or occupied.");
        }
        if (subtree.rootNode != nullptr) {
            parent->rightChild = subtree.rootNode;
            subtree.rootNode->parentNode = parent;
            nodeCount += subtree.nodeCount;
            updateHeightAbove(parent);
            subtree.rootNode = nullptr;
            subtree.nodeCount = 0;
        }
        return parent;
    }

    /**
     * @brief 先序遍历（根 -> 左 -> 右）
     * @param visit 对每个结点数据的访问函数对象
     */
    template <typename Visitor>
    void traversePreOrder(Visitor visit) const {
        preOrderHelper(rootNode, visit);
    }

    /**
     * @brief 中序遍历（左 -> 根 -> 右）
     * @param visit 对每个结点数据的访问函数对象
     */
    template <typename Visitor>
    void traverseInOrder(Visitor visit) const {
        inOrderHelper(rootNode, visit);
    }

    /**
     * @brief 后序遍历（左 -> 右 -> 根）
     * @param visit 对每个结点数据的访问函数对象
     */
    template <typename Visitor>
    void traversePostOrder(Visitor visit) const {
        postOrderHelper(rootNode, visit);
    }

    /**
     * @brief 层次遍历（利用自编 Queue 按层从上到下、从左到右访问）
     * @param visit 对每个结点数据的访问函数对象
     */
    template <typename Visitor>
    void traverseLevelOrder(Visitor visit) const {
        if (rootNode == nullptr) {
            return;
        }
        Queue<BinNode<T>*> nodeQueue;
        nodeQueue.enqueue(rootNode);
        while (!nodeQueue.empty()) {
            BinNode<T>* current = nodeQueue.dequeue();
            visit(current->data);
            if (current->leftChild != nullptr) {
                nodeQueue.enqueue(current->leftChild);
            }
            if (current->rightChild != nullptr) {
                nodeQueue.enqueue(current->rightChild);
            }
        }
    }

    /**
     * @brief 清空整棵二叉树
     */
    void clear() {
        releaseSubtree(rootNode);
        rootNode = nullptr;
        nodeCount = 0;
    }
};

} // namespace mystl

#endif // MYSTL_BINTREE_HPP
