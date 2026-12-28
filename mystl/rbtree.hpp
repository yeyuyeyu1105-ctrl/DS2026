#ifndef MYSTL_RBTREE_HPP
#define MYSTL_RBTREE_HPP

#include "bst.hpp"

namespace mystl {

// ============================================================================
// 红黑树模板类 RedBlackTree
// 红黑树的 4 条核心规则（这里 height 字段统一表示“黑高度”，空结点黑高度为 0）：
// 1. 树根必须是黑色（BLACK）。
// 2. 所有外部空结点（nullptr）视作黑色。
// 3. 红色结点的孩子不能是红色（即不存在相邻的“双红”父子）。
// 4. 从任意结点出发到其所有后代空结点的路径上，经过的黑结点数量（黑高度）完全相同。
// 相比 AVL 树：红黑树插入/删除旋转次数更少（均摊 O(1) 次拓扑变动），更适合频繁写操作。
// ============================================================================
template <typename T>
class RedBlackTree : public BST<T> {
private:
    /**
     * @brief 判断结点是否为黑色（空指针按规则 2 视为黑色）
     */
    static bool isBlack(const BSTNode<T>* node) {
        return node == nullptr || node->color == NodeColor::BLACK;
    }

    /**
     * @brief 判断结点是否为红色
     */
    static bool isRed(const BSTNode<T>* node) {
        return !isBlack(node);
    }

    /**
     * @brief 安全读取黑高度（空结点黑高度为 0）
     */
    static int blackStature(const BSTNode<T>* node) {
        return (node != nullptr) ? node->height : 0;
    }

    /**
     * @brief 更新结点的黑高度：左右子树最大黑高度 + (若自身为黑则加 1)
     */
    int updateHeight(BSTNode<T>* node) override {
        int leftBlack = blackStature(node->leftChild);
        int rightBlack = blackStature(node->rightChild);
        int childMax = (leftBlack > rightBlack) ? leftBlack : rightBlack;
        node->height = childMax + (isBlack(node) ? 1 : 0);
        return node->height;
    }

    /**
     * @brief 修复“双红缺陷”（新插入结点和它的父结点都是红色）
     * 为什么新插入的结点默认都先涂成红色？
     * 因为涂成黑色会立刻破坏第 4 条规则（整条路径黑高度多 1），修复起来极其麻烦；
     * 涂成红色至少黑高度完全合法，唯一可能违背的只有第 3 条（双红），且可通过看“叔叔颜色”解决。
     * @param currentNode 当前触发双红的红结点
     */
    void solveDoubleRed(BSTNode<T>* currentNode) {
        // 到达树根：直接染黑，全树黑高度统一加 1
        if (currentNode->parentNode == nullptr) {
            currentNode->color = NodeColor::BLACK;
            ++currentNode->height;
            return;
        }

        BSTNode<T>* parent = currentNode->parentNode;
        if (isBlack(parent)) {
            return; // 父结点已经是黑，双红已消失
        }

        BSTNode<T>* grandParent = parent->parentNode;
        BSTNode<T>* uncle = (parent == grandParent->leftChild) ? grandParent->rightChild : grandParent->leftChild;

        if (isBlack(uncle)) {
            // 情况 RR-1：叔叔是黑色（或空）。通过 3+4 重构拉平，新局部根变黑、两子变红
            BSTNode<T>* newRoot = this->rotateAtAndReconnect(currentNode);
            newRoot->color = NodeColor::BLACK;
            if (newRoot->leftChild != nullptr) {
                newRoot->leftChild->color = NodeColor::RED;
                updateHeight(newRoot->leftChild);
            }
            if (newRoot->rightChild != nullptr) {
                newRoot->rightChild->color = NodeColor::RED;
                updateHeight(newRoot->rightChild);
            }
            updateHeight(newRoot);
        } else {
            // 情况 RR-2：叔叔也是红色。不用旋转！直接把父和叔都变黑、祖父变红，问题上移给祖父
            parent->color = NodeColor::BLACK;
            ++parent->height;
            uncle->color = NodeColor::BLACK;
            ++uncle->height;
            grandParent->color = NodeColor::RED;
            solveDoubleRed(grandParent);
        }
    }

    /**
     * @brief 修复“双黑缺陷”（真正被删除的是黑结点，且顶替者也是黑结点，导致该支路黑高度少 1）
     * @param replacement 顶替位置的新结点（可能为 nullptr）
     * @param parent replacement 的父结点（当 replacement 为 nullptr 时靠它往上找兄弟）
     */
    void solveDoubleBlack(BSTNode<T>* replacement, BSTNode<T>* parent) {
        if (parent == nullptr) {
            return;
        }
        BSTNode<T>* sibling = (replacement == parent->leftChild) ? parent->rightChild : parent->leftChild;

        if (isBlack(sibling)) {
            // 查看黑兄弟是否有至少一个红孩子
            BSTNode<T>* redNephew = nullptr;
            if (isRed(sibling->leftChild)) {
                redNephew = sibling->leftChild;
            } else if (isRed(sibling->rightChild)) {
                redNephew = sibling->rightChild;
            }

            if (redNephew != nullptr) {
                // 情况 BB-1：黑兄弟有红侄子 -> 借一个红侄子来做 3+4 重构，把缺的黑补回来
                NodeColor originalParentColor = parent->color;
                BSTNode<T>* newRoot = this->rotateAtAndReconnect(redNephew);
                if (newRoot->leftChild != nullptr) {
                    newRoot->leftChild->color = NodeColor::BLACK;
                    updateHeight(newRoot->leftChild);
                }
                if (newRoot->rightChild != nullptr) {
                    newRoot->rightChild->color = NodeColor::BLACK;
                    updateHeight(newRoot->rightChild);
                }
                newRoot->color = originalParentColor;
                updateHeight(newRoot);
            } else {
                // 情况 BB-2：黑兄弟的两个孩子都是黑 -> 让兄弟变红以自降黑高，与当前侧对齐
                sibling->color = NodeColor::RED;
                --sibling->height;
                if (isRed(parent)) {
                    // BB-2R：父亲原本是红，直接染黑即可补回整体黑高
                    parent->color = NodeColor::BLACK;
                } else {
                    // BB-2B：父亲原本也是黑，整棵子树黑高少 1，把双黑继续向上传递
                    --parent->height;
                    solveDoubleBlack(parent, parent->parentNode);
                }
            }
        } else {
            // 情况 BB-3：兄弟是红色（那么父亲必为黑）
            // 通过一次单旋把红兄弟转上来并染黑、父亲染红，从而在 replacement 旁换出一个黑兄弟，
            // 接下来立刻转入 BB-1 或 BB-2R 结束！
            sibling->color = NodeColor::BLACK;
            parent->color = NodeColor::RED;
            BSTNode<T>* sameSideNephew = (sibling == parent->leftChild) ? sibling->leftChild : sibling->rightChild;
            this->rotateAtAndReconnect(sameSideNephew);
            solveDoubleBlack(replacement, parent);
        }
    }

public:
    /**
     * @brief 向红黑树插入一个值
     * @param value 要插入的值
     * @return 插入成功返回新结点指针，重复则返回 nullptr
     */
    BSTNode<T>* insert(const T& value) override {
        BSTNode<T>* found = this->search(value);
        if (found != nullptr) {
            return nullptr;
        }
        BSTNode<T>* newNode = new BSTNode<T>(value, this->hotNode, nullptr, nullptr, 0, NodeColor::RED);
        if (this->hotNode == nullptr) {
            this->rootNode = newNode;
        } else if (value < this->hotNode->data) {
            this->hotNode->leftChild = newNode;
        } else {
            this->hotNode->rightChild = newNode;
        }
        ++this->nodeCount;
        solveDoubleRed(newNode);
        return newNode;
    }

    /**
     * @brief 从红黑树删除指定值
     * @param target 要删除的值
     * @return 删除成功返回 true，未找到返回 false
     */
    bool remove(const T& target) override {
        BSTNode<T>* found = this->search(target);
        if (found == nullptr) {
            return false;
        }
        NodeColor deletedColor = NodeColor::RED;
        BSTNode<T>* replacement = this->removeAt(found, this->hotNode, &deletedColor);

        if (this->nodeCount == 0) {
            return true;
        }
        // 如果删掉的是根结点，新根必须染黑
        if (this->hotNode == nullptr) {
            this->rootNode->color = NodeColor::BLACK;
            updateHeight(this->rootNode);
            return true;
        }
        // 如果被删掉的物理结点本来就是红色，黑高度毫无影响，直接完成
        if (deletedColor == NodeColor::RED) {
            return true;
        }
        // 如果顶替者本身是红色，把它涂黑就刚好补上被删黑结点的数量
        if (isRed(replacement)) {
            replacement->color = NodeColor::BLACK;
            updateHeight(replacement);
            return true;
        }
        // 真正删掉黑且顶替者也是黑（空或黑），触发双黑修复
        solveDoubleBlack(replacement, this->hotNode);
        return true;
    }
};

} // namespace mystl

#endif // MYSTL_RBTREE_HPP
