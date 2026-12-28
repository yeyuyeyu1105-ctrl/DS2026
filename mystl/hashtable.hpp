#ifndef MYSTL_HASHTABLE_HPP
#define MYSTL_HASHTABLE_HPP

#include "bitmap.hpp"
#include "vector.hpp"
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>

namespace mystl {

// ============================================================================
// 散列表（哈希表）模板类 HashTable（开放定址法 + 线性探测 + 懒惰删除）
// 为什么在开放定址法里删除元素不能直接把槽位清空，而必须用“懒惰删除标记”？
// 假设键值 A 和 B 冲突，B 顺延存到了 A 后面的位置。如果以后把 A 直接抹成完全空槽，
// 后续查找 B 时走到 A 的位置就会误以为“探测链断了、B 不存在”，导致查找失败！
// 用 Bitmap 记录“曾被占用但已删除（lazilyRemoved）”即可保证查找链不断裂，
// 同时该槽位在插入新元素时仍可被重新复用。
// ============================================================================
template <typename KeyType, typename ValueType, typename HashFunc = std::hash<KeyType>>
class HashTable {
private:
    struct Entry {
        KeyType key;
        ValueType value;
        bool isOccupied; // 该槽位当前是否存放着有效元素

        Entry() : key(), value(), isOccupied(false) {}
        Entry(const KeyType& entryKey, const ValueType& entryValue)
            : key(entryKey), value(entryValue), isOccupied(true) {}
    };

    Vector<Entry> buckets;      // 散列桶数组
    Bitmap lazilyRemoved;       // 懒惰删除标记位图
    int bucketCapacity;         // 当前桶总数（选取质数以减少聚集冲突）
    int activeCount;            // 当前有效元素个数
    int removedCount;           // 带有懒惰删除标记的槽位数
    HashFunc hashFunction;      // 散列函数对象

    /**
     * @brief 判断整数 number 是否为质数
     */
    static bool isPrime(int number) {
        if (number < 2) {
            return false;
        }
        for (int i = 2; i * i <= number; ++i) {
            if (number % i == 0) {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief 寻找不小于 minCapacity 的最小质数作为表长
     * 为什么表长取质数？因为质数与绝大多数步长互质，能把键值的余数尽可能均匀打散。
     */
    static int nextPrime(int minCapacity) {
        int candidate = (minCapacity < 11) ? 11 : minCapacity;
        while (!isPrime(candidate)) {
            ++candidate;
        }
        return candidate;
    }

    /**
     * @brief 计算键 key 对应的初始桶下标
     */
    int computeBucketIndex(const KeyType& key) const {
        size_t rawHash = hashFunction(key);
        return static_cast<int>(rawHash % static_cast<size_t>(bucketCapacity));
    }

    /**
     * @brief 沿线性探测链查找 key 所在的桶（若找到），否则返回 -1
     */
    int probeForHit(const KeyType& key) const {
        int index = computeBucketIndex(key);
        int probed = 0;
        while (probed < bucketCapacity) {
            if (buckets[index].isOccupied && buckets[index].key == key) {
                return index;
            }
            // 只有遇到“既没有有效元素、也不是懒惰删除”的彻底空槽，才说明查找彻底失败
            if (!buckets[index].isOccupied && !lazilyRemoved.testBit(index)) {
                return -1;
            }
            index = (index + 1) % bucketCapacity;
            ++probed;
        }
        return -1;
    }

    /**
     * @brief 沿探测链寻找第一个可以安全写入新键值对的空桶（优先复用遇到的第一个懒惰删除槽）
     */
    int probeForFreeSlot(const KeyType& key) const {
        int index = computeBucketIndex(key);
        while (buckets[index].isOccupied) {
            index = (index + 1) % bucketCapacity;
        }
        return index;
    }

    /**
     * @brief 重散列（扩容并清理所有懒惰删除标记，保持较低的装填因子以维持 O(1) 平均查找）
     */
    void rehash() {
        Vector<Entry> oldBuckets = buckets;
        int oldCapacity = bucketCapacity;

        bucketCapacity = nextPrime(oldCapacity * 2);
        buckets = Vector<Entry>(bucketCapacity, Entry());
        lazilyRemoved = Bitmap(bucketCapacity);
        activeCount = 0;
        removedCount = 0;

        for (int i = 0; i < oldCapacity; ++i) {
            if (oldBuckets[i].isOccupied) {
                put(oldBuckets[i].key, oldBuckets[i].value);
            }
        }
    }

public:
    /**
     * @brief 构造函数，创建指定初始容量的散列表
     * @param initialCapacity 预期初始容量，会自动取为不小于该值的质数
     */
    explicit HashTable(int initialCapacity = 17)
        : buckets(),
          lazilyRemoved(nextPrime(initialCapacity)),
          bucketCapacity(nextPrime(initialCapacity)),
          activeCount(0),
          removedCount(0) {
        buckets = Vector<Entry>(bucketCapacity, Entry());
    }

    /**
     * @brief 获取当前有效键值对数量
     */
    int size() const {
        return activeCount;
    }

    /**
     * @brief 判断散列表是否为空
     */
    bool empty() const {
        return activeCount == 0;
    }

    /**
     * @brief 插入或更新键值对（若 key 已存在则覆盖其 value）
     * 装填因子 (activeCount + removedCount) / bucketCapacity > 0.5 时触发重散列，
     * 防止线性探测聚集导致性能退化。
     * @param key 键
     * @param value 值
     * @return 若为新插入键返回 true，若更新已有键返回 false
     */
    bool put(const KeyType& key, const ValueType& value) {
        int hitIndex = probeForHit(key);
        if (hitIndex != -1) {
            buckets[hitIndex].value = value;
            return false;
        }

        // 装填因子超过 50% 时扩容重散列
        if ((activeCount + removedCount) * 2 >= bucketCapacity) {
            rehash();
        }

        int freeSlot = probeForFreeSlot(key);
        if (lazilyRemoved.testBit(freeSlot)) {
            lazilyRemoved.clearBit(freeSlot);
            --removedCount;
        }
        buckets[freeSlot] = Entry(key, value);
        ++activeCount;
        return true;
    }

    /**
     * @brief 查找指定键对应的值指针
     * @param key 要查找的键
     * @return 找到返回值的指针，未找到返回 nullptr
     */
    ValueType* get(const KeyType& key) {
        int hitIndex = probeForHit(key);
        if (hitIndex == -1) {
            return nullptr;
        }
        return &buckets[hitIndex].value;
    }

    /**
     * @brief 只读查找指定键对应的值指针
     */
    const ValueType* get(const KeyType& key) const {
        int hitIndex = probeForHit(key);
        if (hitIndex == -1) {
            return nullptr;
        }
        return &buckets[hitIndex].value;
    }

    /**
     * @brief 判断键是否存在
     */
    bool contains(const KeyType& key) const {
        return probeForHit(key) != -1;
    }

    /**
     * @brief 删除指定键（打上懒惰删除标记）
     * @param key 要删除的键
     * @return 删除成功返回 true，不存在返回 false
     */
    bool remove(const KeyType& key) {
        int hitIndex = probeForHit(key);
        if (hitIndex == -1) {
            return false;
        }
        buckets[hitIndex].isOccupied = false;
        lazilyRemoved.setBit(hitIndex);
        --activeCount;
        ++removedCount;
        return true;
    }
};

} // namespace mystl

#endif // MYSTL_HASHTABLE_HPP
