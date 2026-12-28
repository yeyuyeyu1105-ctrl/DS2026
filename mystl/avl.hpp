#ifndef MYSTL_AVL_HPP
#define MYSTL_AVL_HPP

#include "bst.hpp"
#include <cmath>

namespace mystl {

// ============================================================================
// AVL 平衡二叉搜索树模板类 AVLTree
// 为什么要发明 AVL 树？
// 普通 BST 在按升序依次插入 1, 2, 3, ..., n 时会退化成一条单链表，查找退化为 O(n)。
// AVL 树规定：任何结点的左右子树高度差（平衡因子）绝对值不超过 1，从而把整棵树的
// 高度死死锁在 O(log n)，保证查找、插入、删除的最坏时间复杂度都是 O(log n)。
// ============================================================================
template <typename T>
class AVLTree : public BST<T> {
private:
    /**
     * @brief 计算结点的平衡因子（左子树高度 - 右子树高度）
     * @param node 目标结点
     * @return 平衡因子
     */
    static int balanceFactor(const BSTNode<T>* node) {
        return BST<T>::stature(node->leftChild) - BST<T>::stature(node->rightChild);
    }

    /**
     * @brief 判断结点是否满足 AVL 平衡条件（|平衡因子| <= 1）
     * @param node 目标结点
     * @return 平衡返回 true，失衡返回 false
     */
    static bool isAvlBalanced(const BSTNode<T>* node) {
        int factor = balanceFactor(node);
        return factor >= -1 && factor <= 1;
    }

    /**
     * @brief 在左右孩子中选择较高的那一个（若等高，优先选与自身同侧的孩子以触发更简单的单旋）
     * @param node 失衡祖先结点
     * @return 更高的孩子结点指针
     */
    static BSTNode<T>* tallerChild(const BSTNode<T>* node) {
        int leftHeight = BST<T>::stature(node->leftChild);
        int rightHeight = BST<T>::stature(node->rightChild);
        if (leftHeight > rightHeight) {
            return node->leftChild;
        }
        if (rightHeight > leftHeight) {
            return node->rightChild;
        }
        // 左右等高时，与 node 同侧者优先（LL 或 RR，只需一次单旋即可恢复）
        if (node->parentNode != nullptr && node == node->parentNode->leftChild) {
            return node->leftChild;
        }
        return node->rightChild;
    }

public:
    /**
     * @brief 插入新值，并在必要时通过最多 1 次局部重构恢复全树平衡
     * 为什么 AVL 插入最多只需做 1 次局部旋转（O(1) 次旋转）？
     * 因为旋转后，新局部子树的高度刚好恢复到插入之前的高度，所以更上层的祖先
     * 完全感受不到高度变化，无需继续向上调整！
     * @param value 要插入的值
     * @return 插入成功返回新结点指针，重复则返回 nullptr
     */
    BSTNode<T>* insert(const T& value) override {
        BSTNode<T>* found = this->search(value);
        if (found != nullptr) {
            return nullptr;
        }
        BSTNode<T>* newNode = new BSTNode<T>(value, this->hotNode);
        if (this->hotNode == nullptr) {
            this->rootNode = newNode;
            this->nodeCount = 1;
            return newNode;
        }
        if (value < this->hotNode->data) {
            this->hotNode->leftChild = newNode;
        } else {
            this->hotNode->rightChild = newNode;
        }
        ++this->nodeCount;

        // 从新结点的父结点开始逐层向上检查是否失衡
        for (BSTNode<T>* ancestor = this->hotNode; ancestor != nullptr; ancestor = ancestor->parentNode) {
            if (!isAvlBalanced(ancestor)) {
                // 取失衡祖先更高孩子的更高孩子（v），执行 3+4 重构即恢复平衡
                this->rotateAtAndReconnect(tallerChild(tallerChild(ancestor)));
                break;
            }
            this->updateHeight(ancestor);
        }
        return newNode;
    }

    /**
     * @brief 删除指定值，并自底向上逐层检查并修复所有可能的失衡祖先
     * 为什么 AVL 删除可能需要向上连续修复 O(log n) 次（不能像插入那样 break）？
     * 因为删除导致子树变矮后，即便旋转恢复了当前层的局部平衡，该局部整体高度
     * 仍可能比删除前矮了 1，从而引发更高层祖先新的失衡（即“失衡传播”）。
     * @param target 要删除的值
     * @return 删除成功返回 true，未找到返回 false
     */
    bool remove(const T& target) override {
        BSTNode<T>* found = this->search(target);
        if (found == nullptr) {
            return false;
        }
        this->removeAt(found, this->hotNode);

        for (BSTNode<T>* ancestor = this->hotNode; ancestor != nullptr;) {
            if (!isAvlBalanced(ancestor)) {
                ancestor = this->rotateAtAndReconnect(tallerChild(tallerChild(ancestor)));
            } else {
                this->updateHeight(ancestor);
            }
            ancestor = ancestor->parentNode;
        }
        return true;
    }
};

} // namespace mystl

#endif // MYSTL_AVL_HPP
