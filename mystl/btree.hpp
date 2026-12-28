#ifndef MYSTL_BTREE_HPP
#define MYSTL_BTREE_HPP

#include "queue.hpp"
#include "vector.hpp"
#include <stdexcept>

namespace mystl {

// ============================================================================
// B 树结点结构体 BTNode
// 核心特征：一个结点同时存储多个有序关键码 keys 和多条分支 children。
// 若结点的关键码数量为 k，则孩子分支数恒为 k + 1。
// ============================================================================
template <typename T>
struct BTNode {
    BTNode* parentNode;          // 父结点指针
    Vector<T> keys;              // 内部升序关键码序列
    Vector<BTNode*> children;    // 孩子分支序列（长度恒比 keys 多 1）

    /**
     * @brief 构造一个空的 B 树根结点（初始 0 个关键码，1 个空孩子槽）
     */
    BTNode() : parentNode(nullptr) {
        children.pushBack(nullptr);
    }

    /**
     * @brief 构造带有一个初始关键码和两个孩子分支的结点
     */
    BTNode(const T& firstKey, BTNode* leftChild = nullptr, BTNode* rightChild = nullptr)
        : parentNode(nullptr) {
        keys.pushBack(firstKey);
        children.pushBack(leftChild);
        children.pushBack(rightChild);
        if (leftChild != nullptr) {
            leftChild->parentNode = this;
        }
        if (rightChild != nullptr) {
            rightChild->parentNode = this;
        }
    }
};

// ============================================================================
// B 树模板类 BTree（默认 4 阶 B 树，也称 2-3-4 树）
// 为什么要使用 B 树？
// 在磁盘、数据库索引或大数据存储中，访问一次磁盘块比内存慢几十万倍。
// 把二叉树“胖化”成 m 阶多路搜索树，每个结点装满一整个磁盘页的关键码，
// 就能把数百万条记录的树高压缩到区区 3~4 层，极大减少外存 I/O 次数！
// ============================================================================
template <typename T>
class BTree {
private:
    int keyCount;          // 全树存储的关键码总数
    int orderM;            // B 树的阶数（每个结点最多允许拥有 orderM 个孩子、orderM - 1 个关键码）
    BTNode<T>* rootNode;   // 根结点指针
    BTNode<T>* hotNode;    // 记录查找结束时最后停留的叶子（或命中）结点

    /**
     * @brief 递归释放整棵 B 树
     */
    void releaseSubtree(BTNode<T>* currentNode) {
        if (currentNode == nullptr) {
            return;
        }
        for (int i = 0; i < currentNode->children.size(); ++i) {
            releaseSubtree(currentNode->children[i]);
        }
        delete currentNode;
    }

    /**
     * @brief 在单个结点内部查找不大于 target 的最大关键码下标
     */
    static int findIndexInNode(const BTNode<T>* node, const T& target) {
        int index = 0;
        while (index < node->keys.size() && node->keys[index] <= target) {
            ++index;
        }
        return index - 1;
    }

    /**
     * @brief 处理“上溢”（结点关键码个数达到 orderM，超出上限 orderM - 1）
     * 做法：把中间第 mid 个关键码向上提拔给父结点，自己则一分为二变成左右两个兄弟结点。
     * 这样保证了 B 树永远从“顶部”长高，所有叶子结点的深度始终完全一致！
     */
    void solveOverflow(BTNode<T>* node) {
        while (node->children.size() > orderM) {
            int midIndex = orderM / 2;
            T promotedKey = node->keys[midIndex];

            // 创建右半部分新结点，搬移 midIndex 右侧的所有 keys 和 children
            BTNode<T>* rightSibling = new BTNode<T>();
            rightSibling->children.popBack(); // 弹出默认自带的 nullptr 槽位

            for (int i = midIndex + 1; i < node->keys.size(); ++i) {
                rightSibling->keys.pushBack(node->keys[i]);
            }
            for (int i = midIndex + 1; i < node->children.size(); ++i) {
                BTNode<T>* childPtr = node->children[i];
                rightSibling->children.pushBack(childPtr);
                if (childPtr != nullptr) {
                    childPtr->parentNode = rightSibling;
                }
            }

            // 将原结点截断为左半部分
            int removeCount = node->keys.size() - midIndex;
            for (int i = 0; i < removeCount; ++i) {
                node->keys.popBack();
                node->children.popBack();
            }

            BTNode<T>* parent = node->parentNode;
            if (parent == nullptr) {
                // 根结点分裂，整棵树长高一层
                parent = new BTNode<T>(promotedKey, node, rightSibling);
                rootNode = parent;
                break;
            }

            // 将提拔出的关键码插入父结点对应位置，并挂上右兄弟
            int insertPos = findIndexInNode(parent, promotedKey) + 1;
            parent->keys.insert(insertPos, promotedKey);
            parent->children.insert(insertPos + 1, rightSibling);
            rightSibling->parentNode = parent;

            node = parent;
        }
    }

    /**
     * @brief 处理“下溢”（非根结点分支数少于 ceil(orderM / 2)）
     * 策略优先级：1. 能向左/右兄弟借就旋转借位；2. 借不到就与兄弟合并，顺便向父亲要回分隔符。
     */
    void solveUnderflow(BTNode<T>* node) {
        int minChildren = (orderM + 1) / 2;
        while (node->children.size() < minChildren) {
            BTNode<T>* parent = node->parentNode;
            if (parent == nullptr) {
                // 如果是根结点且关键码被抽空了，唯一孩子成为新根，全树降高一层
                if (node->keys.empty() && node->children[0] != nullptr) {
                    rootNode = node->children[0];
                    rootNode->parentNode = nullptr;
                    delete node;
                }
                return;
            }

            // 找到当前结点是父亲的第几个孩子
            int rankInParent = 0;
            while (parent->children[rankInParent] != node) {
                ++rankInParent;
            }

            // 策略 1：尝试向富余的左兄弟借一个关键码（父下降、左兄最大上升）
            if (rankInParent > 0) {
                BTNode<T>* leftSibling = parent->children[rankInParent - 1];
                if (leftSibling->children.size() > minChildren) {
                    node->keys.insert(0, parent->keys[rankInParent - 1]);
                    parent->keys[rankInParent - 1] = leftSibling->keys.popBack();
                    BTNode<T>* movedChild = leftSibling->children.popBack();
                    node->children.insert(0, movedChild);
                    if (movedChild != nullptr) {
                        movedChild->parentNode = node;
                    }
                    return;
                }
            }

            // 策略 2：尝试向富余的右兄弟借一个关键码（父下降、右兄最小上升）
            if (rankInParent < parent->children.size() - 1) {
                BTNode<T>* rightSibling = parent->children[rankInParent + 1];
                if (rightSibling->children.size() > minChildren) {
                    node->keys.pushBack(parent->keys[rankInParent]);
                    parent->keys[rankInParent] = rightSibling->keys.remove(0);
                    BTNode<T>* movedChild = rightSibling->children.remove(0);
                    node->children.pushBack(movedChild);
                    if (movedChild != nullptr) {
                        movedChild->parentNode = node;
                    }
                    return;
                }
            }

            // 策略 3：左右兄弟都不够借，只能与左兄弟或右兄弟合并
            if (rankInParent > 0) {
                BTNode<T>* leftSibling = parent->children[rankInParent - 1];
                leftSibling->keys.pushBack(parent->keys.remove(rankInParent - 1));
                parent->children.remove(rankInParent);

                for (int i = 0; i < node->keys.size(); ++i) {
                    leftSibling->keys.pushBack(node->keys[i]);
                }
                for (int i = 0; i < node->children.size(); ++i) {
                    BTNode<T>* childPtr = node->children[i];
                    leftSibling->children.pushBack(childPtr);
                    if (childPtr != nullptr) {
                        childPtr->parentNode = leftSibling;
                    }
                }
                delete node;
            } else {
                BTNode<T>* rightSibling = parent->children[rankInParent + 1];
                node->keys.pushBack(parent->keys.remove(rankInParent));
                parent->children.remove(rankInParent + 1);

                for (int i = 0; i < rightSibling->keys.size(); ++i) {
                    node->keys.pushBack(rightSibling->keys[i]);
                }
                for (int i = 0; i < rightSibling->children.size(); ++i) {
                    BTNode<T>* childPtr = rightSibling->children[i];
                    node->children.pushBack(childPtr);
                    if (childPtr != nullptr) {
                        childPtr->parentNode = node;
                    }
                }
                delete rightSibling;
            }
            node = parent;
        }
    }

public:
    /**
     * @brief 构造函数，初始化指定阶数的 B 树
     * @param treeOrder B 树阶数（必须 >= 3，默认 4 阶）
     */
    explicit BTree(int treeOrder = 4)
        : keyCount(0), orderM(treeOrder), rootNode(new BTNode<T>()), hotNode(nullptr) {
        if (treeOrder < 3) {
            delete rootNode;
            throw std::invalid_argument("BTree order must be at least 3.");
        }
    }

    /**
     * @brief 析构函数
     */
    ~BTree() {
        releaseSubtree(rootNode);
    }

    /**
     * @brief 获取全树关键码总数
     */
    int size() const {
        return keyCount;
    }

    /**
     * @brief 判断是否为空树
     */
    bool empty() const {
        return keyCount == 0;
    }

    /**
     * @brief 在 B 树中查找目标关键码
     * @param target 目标值
     * @return 找到返回所在结点指针，未找到返回 nullptr
     */
    BTNode<T>* search(const T& target) {
        BTNode<T>* cursor = rootNode;
        hotNode = nullptr;
        while (cursor != nullptr) {
            int pos = findIndexInNode(cursor, target);
            if (pos >= 0 && cursor->keys[pos] == target) {
                return cursor;
            }
            hotNode = cursor;
            cursor = cursor->children[pos + 1];
        }
        return nullptr;
    }

    /**
     * @brief 判断关键码是否存在
     */
    bool contains(const T& target) {
        return search(target) != nullptr;
    }

    /**
     * @brief 插入关键码到 B 树中
     * @param value 要插入的值
     * @return 插入成功返回 true，已存在返回 false
     */
    bool insert(const T& value) {
        if (search(value) != nullptr) {
            return false;
        }
        int insertPos = findIndexInNode(hotNode, value) + 1;
        hotNode->keys.insert(insertPos, value);
        hotNode->children.insert(insertPos + 1, nullptr);
        ++keyCount;
        solveOverflow(hotNode);
        return true;
    }

    /**
     * @brief 从 B 树中删除关键码
     * @param target 要删除的值
     * @return 删除成功返回 true，未找到返回 false
     */
    bool remove(const T& target) {
        BTNode<T>* targetNode = search(target);
        if (targetNode == nullptr) {
            return false;
        }
        int keyIdx = findIndexInNode(targetNode, target);

        // 若不是最底层叶子结点，用右分支最小关键码（直接后继）替换，转为叶子删除
        if (targetNode->children[0] != nullptr) {
            BTNode<T>* succNode = targetNode->children[keyIdx + 1];
            while (succNode->children[0] != nullptr) {
                succNode = succNode->children[0];
            }
            targetNode->keys[keyIdx] = succNode->keys[0];
            targetNode = succNode;
            keyIdx = 0;
        }

        targetNode->keys.remove(keyIdx);
        targetNode->children.remove(keyIdx + 1);
        --keyCount;
        solveUnderflow(targetNode);
        return true;
    }
};

} // namespace mystl

#endif // MYSTL_BTREE_HPP
