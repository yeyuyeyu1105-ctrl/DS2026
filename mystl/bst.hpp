#ifndef MYSTL_BST_HPP
#define MYSTL_BST_HPP

#include <algorithm>
#include <utility>

namespace mystl {

// 节点颜色枚举（供红黑树使用，普通 BST / AVL / Splay 忽略该字段）
enum class NodeColor {
    RED,
    BLACK
};

// ============================================================================
// 二叉搜索树结点结构体 BSTNode
// ============================================================================
template <typename T>
struct BSTNode {
    T data;              // 结点保存的关键码/数据
    BSTNode* parentNode; // 父结点指针
    BSTNode* leftChild;  // 左孩子指针
    BSTNode* rightChild; // 右孩子指针
    int height;          // 高度（在 AVL 中代表树高，在红黑树中代表黑高度）
    NodeColor color;     // 结点颜色（仅红黑树使用）

    /**
     * @brief 构造搜索树结点
     * @param value 结点数据
     * @param parent 父结点指针
     * @param left 左孩子指针
     * @param right 右孩子指针
     * @param initialHeight 初始高度
     * @param initialColor 初始颜色（默认红色，方便红黑树新结点插入）
     */
    explicit BSTNode(const T& value = T(),
                     BSTNode* parent = nullptr,
                     BSTNode* left = nullptr,
                     BSTNode* right = nullptr,
                     int initialHeight = 0,
                     NodeColor initialColor = NodeColor::RED)
        : data(value),
          parentNode(parent),
          leftChild(left),
          rightChild(right),
          height(initialHeight),
          color(initialColor) {}
};

// ============================================================================
// 二叉搜索树模板类 BST（同时作为 AVL、伸展树 Splay、红黑树 RBTree 的基类）
// 核心性质：任意结点的“左子树所有值 < 当前结点值 < 右子树所有值”。
// 因此中序遍历一棵 BST 必然得到一个严格升序序列！
// ============================================================================
template <typename T>
class BST {
protected:
    int nodeCount;       // 总结点数
    BSTNode<T>* rootNode; // 根结点指针
    BSTNode<T>* hotNode;  // 辅助指针：记录每次查找结束时“最后一个非空访问结点”
                          // （如果查找失败，新结点就应该插在这个 hotNode 的下面）

    /**
     * @brief 安全获取结点高度（空指针高度约定为 -1）
     * @param node 目标结点指针
     * @return 结点高度
     */
    static int stature(const BSTNode<T>* node) {
        return (node != nullptr) ? node->height : -1;
    }

    /**
     * @brief 获取“从父结点指向当前结点 targetNode 的指针引用”
     * 为什么要写这个小工具？
     * 因为旋转或删除时，必须修改父结点的 leftChild 或 rightChild（如果是根则修改 rootNode）。
     * 通过返回“指针的引用”，无论 targetNode 是左孩子、右孩子还是树根，都可以统一写成：
     * fromParentTo(targetNode) = newChild;
     * @param targetNode 目标结点
     * @return 指向该结点的父指针引用
     */
    BSTNode<T>*& fromParentTo(BSTNode<T>* targetNode) {
        if (targetNode->parentNode == nullptr) {
            return rootNode;
        }
        if (targetNode == targetNode->parentNode->leftChild) {
            return targetNode->parentNode->leftChild;
        }
        return targetNode->parentNode->rightChild;
    }

    /**
     * @brief 更新单个结点的高度
     * @param node 目标结点
     * @return 更新后的高度
     */
    virtual int updateHeight(BSTNode<T>* node) {
        int leftHeight = stature(node->leftChild);
        int rightHeight = stature(node->rightChild);
        node->height = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
        return node->height;
    }

    /**
     * @brief 从 node 开始向上更新路径上所有祖先的高度
     * @param node 起始结点
     */
    void updateHeightAbove(BSTNode<T>* node) {
        while (node != nullptr) {
            updateHeight(node);
            node = node->parentNode;
        }
    }

    /**
     * @brief 经典的“3+4 重构”算法（connect34）
     * 为什么要学 3+4 重构而不是死记硬背左旋、右旋、先左后右、先右后左 4 种情况？
     * 无论是哪种旋转失衡，本质上都只是在调整 3 个结点（v, p, g）和它们挂载的 4 棵子树。
     * 按中序遍历从小到大把这 3 个结点排成 a < b < c，把 4 棵子树排成 t0, t1, t2, t3：
     * 重构后的新局部树永远是：b 当新根，a 当 b 的左孩子（挂 t0, t1），c 当 b 的右孩子（挂 t2, t3）！
     * 这样 4 种旋转情况直接统一成 1 个函数，永远不会写错指针！
     * @return 重构后局部子树的根结点 b
     */
    BSTNode<T>* connect34(BSTNode<T>* nodeA,
                          BSTNode<T>* nodeB,
                          BSTNode<T>* nodeC,
                          BSTNode<T>* subtree0,
                          BSTNode<T>* subtree1,
                          BSTNode<T>* subtree2,
                          BSTNode<T>* subtree3) {
        nodeA->leftChild = subtree0;
        if (subtree0 != nullptr) {
            subtree0->parentNode = nodeA;
        }
        nodeA->rightChild = subtree1;
        if (subtree1 != nullptr) {
            subtree1->parentNode = nodeA;
        }
        updateHeight(nodeA);

        nodeC->leftChild = subtree2;
        if (subtree2 != nullptr) {
            subtree2->parentNode = nodeC;
        }
        nodeC->rightChild = subtree3;
        if (subtree3 != nullptr) {
            subtree3->parentNode = nodeC;
        }
        updateHeight(nodeC);

        nodeB->leftChild = nodeA;
        nodeA->parentNode = nodeB;
        nodeB->rightChild = nodeC;
        nodeC->parentNode = nodeB;
        updateHeight(nodeB);

        return nodeB;
    }

    /**
     * @brief 针对祖父-父-子三代结点 (g-p-v) 自动识别旋转类型并完成 3+4 重构和回连
     * @param lowestNode 孙子结点 v
     * @return 重构后新的局部根结点
     */
    BSTNode<T>* rotateAtAndReconnect(BSTNode<T>* lowestNode) {
        BSTNode<T>* parent = lowestNode->parentNode;
        BSTNode<T>* grandParent = parent->parentNode;
        BSTNode<T>* upperAncestor = grandParent->parentNode;
        bool wasLeftOfAncestor = (upperAncestor != nullptr && grandParent == upperAncestor->leftChild);

        BSTNode<T>* newLocalRoot = nullptr;
        if (parent == grandParent->leftChild) {
            if (lowestNode == parent->leftChild) {
                // 左-左（LL / zig-zig）：中序顺序 v < p < g
                newLocalRoot = connect34(lowestNode, parent, grandParent,
                                         lowestNode->leftChild, lowestNode->rightChild,
                                         parent->rightChild, grandParent->rightChild);
            } else {
                // 左-右（LR / zig-zag）：中序顺序 p < v < g
                newLocalRoot = connect34(parent, lowestNode, grandParent,
                                         parent->leftChild, lowestNode->leftChild,
                                         lowestNode->rightChild, grandParent->rightChild);
            }
        } else {
            if (lowestNode == parent->rightChild) {
                // 右-右（RR / zag-zag）：中序顺序 g < p < v
                newLocalRoot = connect34(grandParent, parent, lowestNode,
                                         grandParent->leftChild, parent->leftChild,
                                         lowestNode->leftChild, lowestNode->rightChild);
            } else {
                // 右-左（RL / zag-zig）：中序顺序 g < v < p
                newLocalRoot = connect34(grandParent, lowestNode, parent,
                                         grandParent->leftChild, lowestNode->leftChild,
                                         lowestNode->rightChild, parent->rightChild);
            }
        }

        // 将重构后的局部根结点重新挂回原来的祖父上方
        newLocalRoot->parentNode = upperAncestor;
        if (upperAncestor == nullptr) {
            rootNode = newLocalRoot;
        } else if (wasLeftOfAncestor) {
            upperAncestor->leftChild = newLocalRoot;
        } else {
            upperAncestor->rightChild = newLocalRoot;
        }
        return newLocalRoot;
    }

    /**
     * @brief 递归释放子树内存
     * @param currentNode 当前子树根结点
     */
    void releaseSubtree(BSTNode<T>* currentNode) {
        if (currentNode == nullptr) {
            return;
        }
        releaseSubtree(currentNode->leftChild);
        releaseSubtree(currentNode->rightChild);
        delete currentNode;
    }

    /**
     * @brief 递归深拷贝子树
     * @param sourceNode 源结点
     * @param parent 新结点的父指针
     * @return 新子树根结点
     */
    BSTNode<T>* cloneSubtree(const BSTNode<T>* sourceNode, BSTNode<T>* parent) {
        if (sourceNode == nullptr) {
            return nullptr;
        }
        BSTNode<T>* newNode = new BSTNode<T>(sourceNode->data, parent, nullptr, nullptr,
                                             sourceNode->height, sourceNode->color);
        newNode->leftChild = cloneSubtree(sourceNode->leftChild, newNode);
        newNode->rightChild = cloneSubtree(sourceNode->rightChild, newNode);
        return newNode;
    }

    /**
     * @brief 在搜索树中实际摘除一个结点 targetNode
     * 为什么当被删结点同时有左右两个孩子时，要找“右子树的最左结点（直接后继）”来替身？
     * 因为直接后继在中序遍历中紧挨着被删结点之后，用它的数据替换被删结点后，
     * 仍然严格满足“左小右大”的性质；而且直接后继一定没有左孩子，从而把双分支删除
     * 转化为了极易处理的单分支/叶子删除！
     * @param targetNode 待删除结点指针
     * @param hotOut 输出实际被摘除物理结点的父指针
     * @param deletedColorOut 输出实际被摘除物理结点的颜色（供红黑树使用）
     * @return 顶替物理被删结点位置的新结点指针（可能为 nullptr）
     */
    BSTNode<T>* removeAt(BSTNode<T>* targetNode, BSTNode<T>*& hotOut, NodeColor* deletedColorOut = nullptr) {
        BSTNode<T>* actualToDelete = targetNode;
        BSTNode<T>* replacement = nullptr;

        if (targetNode->leftChild == nullptr) {
            replacement = targetNode->rightChild;
        } else if (targetNode->rightChild == nullptr) {
            replacement = targetNode->leftChild;
        } else {
            // 双孩子情况：寻找直接后继
            actualToDelete = targetNode->rightChild;
            while (actualToDelete->leftChild != nullptr) {
                actualToDelete = actualToDelete->leftChild;
            }
            // 将后继的数据搬到原目标结点，转为删除物理后继结点
            std::swap(targetNode->data, actualToDelete->data);
            replacement = actualToDelete->rightChild;
        }

        if (deletedColorOut != nullptr) {
            *deletedColorOut = actualToDelete->color;
        }

        hotOut = actualToDelete->parentNode;
        fromParentTo(actualToDelete) = replacement;
        if (replacement != nullptr) {
            replacement->parentNode = hotOut;
        }

        delete actualToDelete;
        --nodeCount;
        return replacement;
    }

    template <typename Visitor>
    void inOrderHelper(const BSTNode<T>* currentNode, Visitor visit) const {
        if (currentNode == nullptr) {
            return;
        }
        inOrderHelper(currentNode->leftChild, visit);
        visit(currentNode->data);
        inOrderHelper(currentNode->rightChild, visit);
    }

public:
    /**
     * @brief 默认构造函数
     */
    BST() : nodeCount(0), rootNode(nullptr), hotNode(nullptr) {}

    /**
     * @brief 拷贝构造函数
     * @param other 源搜索树
     */
    BST(const BST& other) : nodeCount(other.nodeCount), rootNode(nullptr), hotNode(nullptr) {
        rootNode = cloneSubtree(other.rootNode, nullptr);
    }

    /**
     * @brief 拷贝赋值运算符
     * @param other 源搜索树
     * @return 当前对象引用
     */
    BST& operator=(const BST& other) {
        if (this == &other) {
            return *this;
        }
        releaseSubtree(rootNode);
        rootNode = cloneSubtree(other.rootNode, nullptr);
        nodeCount = other.nodeCount;
        hotNode = nullptr;
        return *this;
    }

    /**
     * @brief 虚析构函数，确保派生平衡树能够安全释放资源
     */
    virtual ~BST() {
        releaseSubtree(rootNode);
    }

    /**
     * @brief 获取结点数量
     * @return 结点总数
     */
    int size() const {
        return nodeCount;
    }

    /**
     * @brief 判断是否为空
     * @return 为空返回 true
     */
    bool empty() const {
        return nodeCount == 0;
    }

    /**
     * @brief 获取根结点指针（只读调试/校验用）
     * @return 根结点指针
     */
    const BSTNode<T>* root() const {
        return rootNode;
    }

    /**
     * @brief 在二叉搜索树中查找目标值
     * @param target 要查找的值
     * @return 找到返回结点指针，未找到返回 nullptr（此时 hotNode 为其应当插入的父结点）
     */
    virtual BSTNode<T>* search(const T& target) {
        hotNode = nullptr;
        BSTNode<T>* cursor = rootNode;
        while (cursor != nullptr) {
            if (target == cursor->data) {
                return cursor;
            }
            hotNode = cursor;
            if (target < cursor->data) {
                cursor = cursor->leftChild;
            } else {
                cursor = cursor->rightChild;
            }
        }
        return nullptr;
    }

    /**
     * @brief 判断某个值是否存在于树中
     * @param target 目标值
     * @return 存在返回 true，否则返回 false
     */
    bool contains(const T& target) {
        return search(target) != nullptr;
    }

    /**
     * @brief 向 BST 中插入一个值（若已存在则忽略，保持集合语义）
     * @param value 要插入的值
     * @return 插入成功返回新结点指针，若已存在返回 nullptr
     */
    virtual BSTNode<T>* insert(const T& value) {
        BSTNode<T>* found = search(value);
        if (found != nullptr) {
            return nullptr;
        }
        BSTNode<T>* newNode = new BSTNode<T>(value, hotNode);
        if (hotNode == nullptr) {
            rootNode = newNode;
        } else if (value < hotNode->data) {
            hotNode->leftChild = newNode;
        } else {
            hotNode->rightChild = newNode;
        }
        ++nodeCount;
        updateHeightAbove(newNode);
        return newNode;
    }

    /**
     * @brief 从 BST 中删除指定值
     * @param target 要删除的值
     * @return 删除成功返回 true，未找到返回 false
     */
    virtual bool remove(const T& target) {
        BSTNode<T>* found = search(target);
        if (found == nullptr) {
            return false;
        }
        removeAt(found, hotNode);
        updateHeightAbove(hotNode);
        return true;
    }

    /**
     * @brief 中序遍历（输出有序序列）
     * @param visit 访问回调
     */
    template <typename Visitor>
    void traverseInOrder(Visitor visit) const {
        inOrderHelper(rootNode, visit);
    }

    /**
     * @brief 清空整棵树
     */
    void clear() {
        releaseSubtree(rootNode);
        rootNode = nullptr;
        hotNode = nullptr;
        nodeCount = 0;
    }
};

} // namespace mystl

#endif // MYSTL_BST_HPP
