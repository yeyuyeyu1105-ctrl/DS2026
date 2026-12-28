#ifndef MYSTL_SPLAY_HPP
#define MYSTL_SPLAY_HPP

#include "bst.hpp"

namespace mystl {

// ============================================================================
// 伸展树模板类 SplayTree
// 核心思想（局部性原理）：如果某个数据刚刚被访问过，那么它很快还会被再次访问。
// 因此每访问（查找/插入/删除）一个结点，伸展树都会通过“双层伸展（Splay）”把它一路
// 旋转到树根的位置。无需保存任何平衡因子或颜色标记，就能保证均摊复杂度为 O(log n)。
// ============================================================================
template <typename T>
class SplayTree : public BST<T> {
private:
    /**
     * @brief 将左孩子 leftNode 挂载到 parentNode 的左侧，并同步维护父指针
     */
    static void attachAsLeftChild(BSTNode<T>* parentNode, BSTNode<T>* leftNode) {
        parentNode->leftChild = leftNode;
        if (leftNode != nullptr) {
            leftNode->parentNode = parentNode;
        }
    }

    /**
     * @brief 将右孩子 rightNode 挂载到 parentNode 的右侧，并同步维护父指针
     */
    static void attachAsRightChild(BSTNode<T>* parentNode, BSTNode<T>* rightNode) {
        parentNode->rightChild = rightNode;
        if (rightNode != nullptr) {
            rightNode->parentNode = parentNode;
        }
    }

    /**
     * @brief 核心伸展操作：将目标结点 targetNode 逐步旋转提升至树根
     * 为什么要区分 zig-zig（先旋父再旋自己）而不是每次只把 targetNode 单步往上旋？
     * 如果遇到一条很长的斜线只做单旋，虽然 targetNode 上去了，树仍然很深（均摊 O(n)）；
     * 而“同侧先旋父节点、异侧做双旋”能把访问路径上的树高直接折半压缩，这正是
     * 伸展树实现均摊 O(log n) 的秘诀！
     * @param targetNode 要提到根部的结点
     * @return 新的树根结点（即 targetNode）
     */
    BSTNode<T>* splay(BSTNode<T>* targetNode) {
        if (targetNode == nullptr) {
            return nullptr;
        }
        BSTNode<T>* parent = nullptr;
        BSTNode<T>* grandParent = nullptr;

        while ((parent = targetNode->parentNode) != nullptr &&
               (grandParent = parent->parentNode) != nullptr) {
            BSTNode<T>* upperAncestor = grandParent->parentNode;
            bool wasLeft = (upperAncestor != nullptr && grandParent == upperAncestor->leftChild);

            if (targetNode == parent->leftChild) {
                if (parent == grandParent->leftChild) {
                    // zig-zig（同为左）：先以 g 为支点右旋，再以 p 为支点右旋
                    attachAsLeftChild(grandParent, parent->rightChild);
                    attachAsLeftChild(parent, targetNode->rightChild);
                    attachAsRightChild(parent, grandParent);
                    attachAsRightChild(targetNode, parent);
                } else {
                    // zig-zag（父右子左）：右旋 p 再左旋 g
                    attachAsRightChild(grandParent, targetNode->leftChild);
                    attachAsLeftChild(parent, targetNode->rightChild);
                    attachAsLeftChild(targetNode, grandParent);
                    attachAsRightChild(targetNode, parent);
                }
            } else {
                if (parent == grandParent->rightChild) {
                    // zag-zag（同为右）：先以 g 为支点左旋，再以 p 为支点左旋
                    attachAsRightChild(grandParent, parent->leftChild);
                    attachAsRightChild(parent, targetNode->leftChild);
                    attachAsLeftChild(parent, grandParent);
                    attachAsLeftChild(targetNode, parent);
                } else {
                    // zag-zig（父左子右）：左旋 p 再右旋 g
                    attachAsLeftChild(grandParent, targetNode->rightChild);
                    attachAsRightChild(parent, targetNode->leftChild);
                    attachAsLeftChild(targetNode, parent);
                    attachAsRightChild(targetNode, grandParent);
                }
            }

            targetNode->parentNode = upperAncestor;
            if (upperAncestor != nullptr) {
                if (wasLeft) {
                    upperAncestor->leftChild = targetNode;
                } else {
                    upperAncestor->rightChild = targetNode;
                }
            }
            this->updateHeight(grandParent);
            this->updateHeight(parent);
            this->updateHeight(targetNode);
        }

        // 若最后只差一步到根（有父无祖父），补做最后一次单旋（zig 或 zag）
        if ((parent = targetNode->parentNode) != nullptr) {
            if (targetNode == parent->leftChild) {
                attachAsLeftChild(parent, targetNode->rightChild);
                attachAsRightChild(targetNode, parent);
            } else {
                attachAsRightChild(parent, targetNode->leftChild);
                attachAsLeftChild(targetNode, parent);
            }
            targetNode->parentNode = nullptr;
            this->updateHeight(parent);
            this->updateHeight(targetNode);
        }

        this->rootNode = targetNode;
        return targetNode;
    }

public:
    /**
     * @brief 在伸展树中查找 target，无论成功与否都将最后访问的结点伸展至树根
     * @param target 目标值
     * @return 找到返回根结点指针；未找到返回 nullptr（但树根已变成最接近 target 的邻居）
     */
    BSTNode<T>* search(const T& target) override {
        BSTNode<T>* found = BST<T>::search(target);
        if (found != nullptr) {
            splay(found);
            return this->rootNode;
        }
        if (this->hotNode != nullptr) {
            splay(this->hotNode);
        }
        return nullptr;
    }

    /**
     * @brief 插入新值，并让新结点成为新的树根
     * 实现技巧：先查找 value。查找失败时，最接近 value 的结点已经被伸展到了树根；
     * 只需以该树根为分界点把整棵树拆成左半边和右半边，把新结点放到最顶端连接左右即可！
     * @param value 要插入的值
     * @return 插入成功返回新根结点，若已存在返回 nullptr
     */
    BSTNode<T>* insert(const T& value) override {
        if (this->rootNode == nullptr) {
            ++this->nodeCount;
            this->rootNode = new BSTNode<T>(value);
            return this->rootNode;
        }
        if (search(value) != nullptr) {
            return nullptr;
        }

        BSTNode<T>* oldRoot = this->rootNode;
        BSTNode<T>* newRoot = new BSTNode<T>(value);

        if (oldRoot->data < value) {
            attachAsLeftChild(newRoot, oldRoot);
            attachAsRightChild(newRoot, oldRoot->rightChild);
            oldRoot->rightChild = nullptr;
        } else {
            attachAsRightChild(newRoot, oldRoot);
            attachAsLeftChild(newRoot, oldRoot->leftChild);
            oldRoot->leftChild = nullptr;
        }
        ++this->nodeCount;
        this->rootNode = newRoot;
        this->updateHeight(oldRoot);
        this->updateHeight(newRoot);
        return newRoot;
    }

    /**
     * @brief 删除指定值
     * 实现技巧：先查找 target，若存在则它已被伸展到树根。摘除根结点后，
     * 在右子树中再查找一次 target，会把右子树最小结点推到右树根（其左孩子必为空），
     * 顺势把原左子树接上去即完成合并！
     * @param target 要删除的值
     * @return 删除成功返回 true，未找到返回 false
     */
    bool remove(const T& target) override {
        if (this->rootNode == nullptr || search(target) == nullptr) {
            return false;
        }
        BSTNode<T>* oldRoot = this->rootNode;
        BSTNode<T>* leftSubtree = oldRoot->leftChild;
        BSTNode<T>* rightSubtree = oldRoot->rightChild;

        if (leftSubtree == nullptr) {
            this->rootNode = rightSubtree;
            if (this->rootNode != nullptr) {
                this->rootNode->parentNode = nullptr;
            }
        } else if (rightSubtree == nullptr) {
            this->rootNode = leftSubtree;
            this->rootNode->parentNode = nullptr;
        } else {
            // 暂时只保留右子树作为当前树，把右子树最小值伸展到顶部
            rightSubtree->parentNode = nullptr;
            this->rootNode = rightSubtree;
            search(target);
            // 此时新根必然没有左孩子，直接接回原左子树
            attachAsLeftChild(this->rootNode, leftSubtree);
            this->updateHeight(this->rootNode);
        }

        delete oldRoot;
        --this->nodeCount;
        return true;
    }
};

} // namespace mystl

#endif // MYSTL_SPLAY_HPP
