#ifndef MYSTL_SKIPLIST_HPP
#define MYSTL_SKIPLIST_HPP

#include "vector.hpp"
#include <cstdlib>
#include <ctime>

namespace mystl {

// ============================================================================
// 跳表模板类 SkipList（以概率换取平衡的多层有序链表）
// 为什么跳表不用像 AVL 或红黑树那样做复杂的旋转也能达到 O(log n) 查找？
// 普通有序链表查找慢是因为每次只能走 1 步。跳表在原链表之上随机修建了多层“快速通道”：
// 查找时从最高层出发，快步向右跨一大截；遇到比目标大的结点就掉头往下一层走，
// 像坐高铁先大站直达、最后换乘站站停的慢车一样，以极简单纯的链表代码实现了期望 O(log n)！
// ============================================================================
template <typename KeyType, typename ValueType>
class SkipList {
private:
    static constexpr int MAX_LEVEL = 16; // 最高允许修建 16 层快速通道（足以高效容纳百万级数据）

    struct SkipNode {
        KeyType key;
        ValueType value;
        Vector<SkipNode*> forward; // forward[level] 表示当前结点在第 level 层的后继指针

        SkipNode(const KeyType& nodeKey, const ValueType& nodeValue, int nodeHeight)
            : key(nodeKey), value(nodeValue), forward(nodeHeight, nullptr) {}
    };

    SkipNode* headSentinel; // 头哨兵结点，拥有满层高 MAX_LEVEL
    int currentMaxLevel;    // 当前跳表实际使用到的最高层下标（从 0 开始）
    int elemCount;          // 底层有效元素总数

    /**
     * @brief 通过抛硬币随机决定新结点要长到几层高
     * 第 0 层必存在，每多往上一层概率减半（50%），使层数分布呈几何级数递减。
     */
    static int generateRandomLevel() {
        int levelHeight = 1;
        while ((std::rand() & 1) == 0 && levelHeight < MAX_LEVEL) {
            ++levelHeight;
        }
        return levelHeight;
    }

public:
    /**
     * @brief 构造函数，初始化空跳表
     */
    SkipList()
        : headSentinel(new SkipNode(KeyType(), ValueType(), MAX_LEVEL)),
          currentMaxLevel(0),
          elemCount(0) {
        static bool seeded = false;
        if (!seeded) {
            std::srand(static_cast<unsigned int>(std::time(nullptr)));
            seeded = true;
        }
    }

    /**
     * @brief 析构函数，沿着最底层（第 0 层包含全部结点）依次释放内存
     */
    ~SkipList() {
        SkipNode* cursor = headSentinel;
        while (cursor != nullptr) {
            SkipNode* nextNode = cursor->forward[0];
            delete cursor;
            cursor = nextNode;
        }
    }

    /**
     * @brief 获取当前元素总数
     */
    int size() const {
        return elemCount;
    }

    /**
     * @brief 判断跳表是否为空
     */
    bool empty() const {
        return elemCount == 0;
    }

    /**
     * @brief 插入或更新键值对
     * @param key 键
     * @param value 值
     * @return 插入新键返回 true，覆盖已有键返回 false
     */
    bool put(const KeyType& key, const ValueType& value) {
        Vector<SkipNode*> updatePath(MAX_LEVEL, nullptr);
        SkipNode* cursor = headSentinel;

        // 从最高层一路往右下“搜梯”，记录每层恰好落在目标左侧的前驱结点
        for (int level = currentMaxLevel; level >= 0; --level) {
            while (cursor->forward[level] != nullptr && cursor->forward[level]->key < key) {
                cursor = cursor->forward[level];
            }
            updatePath[level] = cursor;
        }

        cursor = cursor->forward[0];
        if (cursor != nullptr && cursor->key == key) {
            cursor->value = value;
            return false;
        }

        int newHeight = generateRandomLevel();
        if (newHeight - 1 > currentMaxLevel) {
            for (int level = currentMaxLevel + 1; level < newHeight; ++level) {
                updatePath[level] = headSentinel;
            }
            currentMaxLevel = newHeight - 1;
        }

        SkipNode* newNode = new SkipNode(key, value, newHeight);
        for (int level = 0; level < newHeight; ++level) {
            newNode->forward[level] = updatePath[level]->forward[level];
            updatePath[level]->forward[level] = newNode;
        }
        ++elemCount;
        return true;
    }

    /**
     * @brief 查找指定键对应的值指针
     * @param key 要查找的键
     * @return 找到返回值的指针，未找到返回 nullptr
     */
    ValueType* get(const KeyType& key) {
        SkipNode* cursor = headSentinel;
        for (int level = currentMaxLevel; level >= 0; --level) {
            while (cursor->forward[level] != nullptr && cursor->forward[level]->key < key) {
                cursor = cursor->forward[level];
            }
        }
        cursor = cursor->forward[0];
        if (cursor != nullptr && cursor->key == key) {
            return &cursor->value;
        }
        return nullptr;
    }

    /**
     * @brief 判断键是否存在
     */
    bool contains(const KeyType& key) {
        return get(key) != nullptr;
    }

    /**
     * @brief 删除指定键
     * @param key 要删除的键
     * @return 删除成功返回 true，未找到返回 false
     */
    bool remove(const KeyType& key) {
        Vector<SkipNode*> updatePath(MAX_LEVEL, nullptr);
        SkipNode* cursor = headSentinel;

        for (int level = currentMaxLevel; level >= 0; --level) {
            while (cursor->forward[level] != nullptr && cursor->forward[level]->key < key) {
                cursor = cursor->forward[level];
            }
            updatePath[level] = cursor;
        }

        SkipNode* targetNode = cursor->forward[0];
        if (targetNode == nullptr || !(targetNode->key == key)) {
            return false;
        }

        // 在该结点出现的所有层中把它的前后连接绕过
        for (int level = 0; level <= currentMaxLevel; ++level) {
            if (updatePath[level]->forward[level] != targetNode) {
                break;
            }
            updatePath[level]->forward[level] = targetNode->forward[level];
        }
        delete targetNode;
        --elemCount;

        // 清理顶部已经变空的冗余层数
        while (currentMaxLevel > 0 && headSentinel->forward[currentMaxLevel] == nullptr) {
            --currentMaxLevel;
        }
        return true;
    }
};

} // namespace mystl

#endif // MYSTL_SKIPLIST_HPP
