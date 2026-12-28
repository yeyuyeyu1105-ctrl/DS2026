#ifndef MYSTL_BITMAP_HPP
#define MYSTL_BITMAP_HPP

#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <string>

namespace mystl {

// ============================================================================
// 位图类 Bitmap
// 核心思想：每个布尔状态只需要 1 个二进制位（bit）即可表示，而 C++ 中最小的
// 可寻址单位是 1 字节（1 byte = 8 bits）。位图通过“位运算”把多个布尔值压缩
// 到字节数组中，空间利用率比 bool 数组提高 8 倍，非常适合实验二保存 Huffman 编码位串。
// ============================================================================
class Bitmap {
private:
    unsigned char* byteArray; // 字节数组存储区
    int byteCount;            // 当前分配的字节数（总比特容量 = byteCount * 8）

    /**
     * @brief 初始化分配指定比特数所需的字节数组并全部清零
     * @param bitCount 需要容纳的比特数量
     */
    void initBytes(int bitCount) {
        if (bitCount < 8) {
            bitCount = 8;
        }
        // (bitCount + 7) / 8 等价于向上取整 ceil(bitCount / 8.0)
        byteCount = (bitCount + 7) / 8;
        byteArray = new unsigned char[byteCount];
        std::memset(byteArray, 0, static_cast<size_t>(byteCount));
    }

public:
    /**
     * @brief 构造函数，创建一个初始容量为 bitCount 位的位图（全 0）
     * @param bitCount 初始比特容量，默认 64 位
     */
    explicit Bitmap(int bitCount = 64) : byteArray(nullptr), byteCount(0) {
        initBytes(bitCount);
    }

    /**
     * @brief 拷贝构造函数
     * @param other 源位图
     */
    Bitmap(const Bitmap& other)
        : byteArray(new unsigned char[other.byteCount]), byteCount(other.byteCount) {
        std::memcpy(byteArray, other.byteArray, static_cast<size_t>(byteCount));
    }

    /**
     * @brief 拷贝赋值运算符
     * @param other 源位图
     * @return 当前位图引用
     */
    Bitmap& operator=(const Bitmap& other) {
        if (this == &other) {
            return *this;
        }
        unsigned char* newBytes = new unsigned char[other.byteCount];
        std::memcpy(newBytes, other.byteArray, static_cast<size_t>(other.byteCount));
        delete[] byteArray;
        byteArray = newBytes;
        byteCount = other.byteCount;
        return *this;
    }

    /**
     * @brief 析构函数，释放字节数组
     */
    ~Bitmap() {
        delete[] byteArray;
    }

    /**
     * @brief 若访问的第 bitIndex 位超出当前容量，自动成倍扩容（保证不越界）
     * @param bitIndex 需要访问的比特下标（从 0 开始）
     */
    void ensureCapacity(int bitIndex) {
        if (bitIndex < 0) {
            throw std::out_of_range("Bitmap bitIndex cannot be negative.");
        }
        if (bitIndex < byteCount * 8) {
            return;
        }
        int newByteCount = byteCount;
        while (newByteCount * 8 <= bitIndex) {
            newByteCount *= 2;
        }
        unsigned char* newBytes = new unsigned char[newByteCount];
        std::memset(newBytes, 0, static_cast<size_t>(newByteCount));
        std::memcpy(newBytes, byteArray, static_cast<size_t>(byteCount));
        delete[] byteArray;
        byteArray = newBytes;
        byteCount = newByteCount;
    }

    /**
     * @brief 将第 bitIndex 位置为 1
     * 原理：bitIndex >> 3 等价于 bitIndex / 8（定位到第几个字节）；
     *      bitIndex & 7 等价于 bitIndex % 8（定位到该字节的第几位）；
     *      用 0x80 >> offset 让最高位对齐阅读顺序（第 0 位在最左），再按位或置 1。
     * @param bitIndex 目标位下标
     */
    void setBit(int bitIndex) {
        ensureCapacity(bitIndex);
        int bytePos = bitIndex >> 3;
        int bitOffset = bitIndex & 0x07;
        byteArray[bytePos] |= static_cast<unsigned char>(0x80 >> bitOffset);
    }

    /**
     * @brief 将第 bitIndex 位置为 0
     * @param bitIndex 目标位下标
     */
    void clearBit(int bitIndex) {
        ensureCapacity(bitIndex);
        int bytePos = bitIndex >> 3;
        int bitOffset = bitIndex & 0x07;
        byteArray[bytePos] &= static_cast<unsigned char>(~(0x80 >> bitOffset));
    }

    /**
     * @brief 查询第 bitIndex 位是否为 1
     * @param bitIndex 目标位下标
     * @return 若该位为 1 返回 true，否则返回 false
     */
    bool testBit(int bitIndex) const {
        if (bitIndex < 0) {
            throw std::out_of_range("Bitmap bitIndex cannot be negative.");
        }
        if (bitIndex >= byteCount * 8) {
            return false;
        }
        int bytePos = bitIndex >> 3;
        int bitOffset = bitIndex & 0x07;
        return (byteArray[bytePos] & static_cast<unsigned char>(0x80 >> bitOffset)) != 0;
    }

    /**
     * @brief 将前 bitLength 位导出为由 '0' 和 '1' 组成的字符串
     * @param bitLength 有效比特长度
     * @return 0/1 位串字符串
     */
    std::string toString(int bitLength) const {
        std::string result;
        result.reserve(static_cast<size_t>(bitLength > 0 ? bitLength : 0));
        for (int i = 0; i < bitLength; ++i) {
            result.push_back(testBit(i) ? '1' : '0');
        }
        return result;
    }

    /**
     * @brief 将整个位图全部清零
     */
    void resetAll() {
        std::memset(byteArray, 0, static_cast<size_t>(byteCount));
    }
};

} // namespace mystl

#endif // MYSTL_BITMAP_HPP
