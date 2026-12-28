#ifndef MYSTL_VECTOR_HPP
#define MYSTL_VECTOR_HPP

#include <stdexcept>
#include <utility>

namespace mystl {

// ============================================================================
// 向量（动态数组）模板类 Vector
// 设计思想：在内存中申请一块连续的数组空间。当元素放满时自动成倍扩容，
//          使单次插入的均摊时间复杂度保持在 O(1)。
// ============================================================================
template <typename T>
class Vector {
private:
    static constexpr int DEFAULT_CAPACITY = 8; // 默认最小容量，避免频繁申请极小内存

    T* elemData;      // 指向连续存储空间首地址的指针
    int elemSize;     // 当前实际存放的元素个数（逻辑大小）
    int capacitySize; // 当前数组总共能容纳的元素个数（物理容量）

    /**
     * @brief 当空间不足时，将底层数组容量扩大为原来的 2 倍
     * 为什么乘以 2 而不是每次只加 1？
     * 因为每次扩容都需要把旧数据全部搬家到新数组（耗时 O(n)）。如果每次只多开 1 个位置，
     * 连续插入 n 个元素会搬家 O(n^2) 次；而每次翻倍扩容，均摊到每次插入的搬移成本只有 O(1)。
     */
    void expandCapacity() {
        if (elemSize < capacitySize) {
            return;
        }
        int newCapacity = (capacitySize < DEFAULT_CAPACITY) ? DEFAULT_CAPACITY : capacitySize * 2;
        T* newData = new T[newCapacity];

        // 逐个拷贝元素（不使用 memcpy，以保证 std::string 等复杂对象能正确构造）
        for (int i = 0; i < elemSize; ++i) {
            newData[i] = std::move(elemData[i]);
        }
        delete[] elemData;
        elemData = newData;
        capacitySize = newCapacity;
    }

    /**
     * @brief 当元素过少时，将底层数组容量缩小为原来的一半，节约内存
     * 为什么在装载率低于 25%（而不是 50%）时才缩容？
     * 为了防止“扩容-缩容抖动”：假设刚在 50% 边缘反复插入、删除 1 个元素，
     * 如果 50% 就缩容会导致每次操作都重新申请和搬移整个数组；留出 25%~50% 的缓冲区间即可避免。
     */
    void shrinkCapacity() {
        if (capacitySize <= DEFAULT_CAPACITY) {
            return;
        }
        if (elemSize * 4 > capacitySize) {
            return;
        }
        int newCapacity = capacitySize / 2;
        if (newCapacity < DEFAULT_CAPACITY) {
            newCapacity = DEFAULT_CAPACITY;
        }
        T* newData = new T[newCapacity];
        for (int i = 0; i < elemSize; ++i) {
            newData[i] = std::move(elemData[i]);
        }
        delete[] elemData;
        elemData = newData;
        capacitySize = newCapacity;
    }

public:
    /**
     * @brief 构造函数，初始化指定容量的空向量
     * @param initialCapacity 初始分配容量，默认为 DEFAULT_CAPACITY
     */
    explicit Vector(int initialCapacity = DEFAULT_CAPACITY)
        : elemData(nullptr), elemSize(0), capacitySize(initialCapacity) {
        if (capacitySize < DEFAULT_CAPACITY) {
            capacitySize = DEFAULT_CAPACITY;
        }
        elemData = new T[capacitySize];
    }

    /**
     * @brief 构造包含 count 个相同初始值的向量
     * @param count 初始元素数量
     * @param defaultValue 每个元素的初始值
     */
    Vector(int count, const T& defaultValue)
        : elemData(nullptr), elemSize(count), capacitySize(DEFAULT_CAPACITY) {
        if (count < 0) {
            throw std::invalid_argument("Vector count cannot be negative.");
        }
        while (capacitySize < count) {
            capacitySize *= 2;
        }
        elemData = new T[capacitySize];
        for (int i = 0; i < elemSize; ++i) {
            elemData[i] = defaultValue;
        }
    }

    /**
     * @brief 拷贝构造函数（深拷贝，避免两个对象共用同一块堆内存导致重复释放）
     * @param other 被拷贝的源向量
     */
    Vector(const Vector& other)
        : elemData(new T[other.capacitySize]),
          elemSize(other.elemSize),
          capacitySize(other.capacitySize) {
        for (int i = 0; i < elemSize; ++i) {
            elemData[i] = other.elemData[i];
        }
    }

    /**
     * @brief 移动构造函数（直接接管临时对象的资源指针，避免无意义拷贝）
     * @param other 被移动的源向量
     */
    Vector(Vector&& other) noexcept
        : elemData(other.elemData),
          elemSize(other.elemSize),
          capacitySize(other.capacitySize) {
        other.elemData = nullptr;
        other.elemSize = 0;
        other.capacitySize = 0;
    }

    /**
     * @brief 拷贝赋值运算符（采用 copy-and-swap 惯用法保证异常安全）
     * @param other 赋值来源向量
     * @return 当前向量的引用
     */
    Vector& operator=(const Vector& other) {
        if (this == &other) {
            return *this;
        }
        Vector tempCopy(other);
        swapWith(tempCopy);
        return *this;
    }

    /**
     * @brief 移动赋值运算符
     * @param other 移动来源向量
     * @return 当前向量的引用
     */
    Vector& operator=(Vector&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] elemData;
        elemData = other.elemData;
        elemSize = other.elemSize;
        capacitySize = other.capacitySize;
        other.elemData = nullptr;
        other.elemSize = 0;
        other.capacitySize = 0;
        return *this;
    }

    /**
     * @brief 析构函数，释放堆上动态申请的数组空间
     */
    ~Vector() {
        delete[] elemData;
    }

    /**
     * @brief 与另一个向量交换底层数据，常数时间 O(1)
     * @param other 要交换的向量
     */
    void swapWith(Vector& other) noexcept {
        std::swap(elemData, other.elemData);
        std::swap(elemSize, other.elemSize);
        std::swap(capacitySize, other.capacitySize);
    }

    /**
     * @brief 获取当前元素个数
     * @return 元素数量
     */
    int size() const {
        return elemSize;
    }

    /**
     * @brief 获取当前底层物理容量
     * @return 容量大小
     */
    int capacity() const {
        return capacitySize;
    }

    /**
     * @brief 判断向量是否为空
     * @return 为空返回 true，否则返回 false
     */
    bool empty() const {
        return elemSize == 0;
    }

    /**
     * @brief 下标访问元素（不进行越界抛异常检查，追求 O(1) 极限速度）
     * @param index 下标位置（0 <= index < size()）
     * @return 目标元素的引用
     */
    T& operator[](int index) {
        return elemData[index];
    }

    /**
     * @brief 只读版本的下标访问
     * @param index 下标位置
     * @return 目标元素的常引用
     */
    const T& operator[](int index) const {
        return elemData[index];
    }

    /**
     * @brief 带越界检查的安全访问方法
     * @param index 下标位置
     * @return 目标元素的引用
     */
    T& at(int index) {
        if (index < 0 || index >= elemSize) {
            throw std::out_of_range("Vector index out of range.");
        }
        return elemData[index];
    }

    /**
     * @brief 只读安全访问方法
     * @param index 下标位置
     * @return 目标元素的常引用
     */
    const T& at(int index) const {
        if (index < 0 || index >= elemSize) {
            throw std::out_of_range("Vector index out of range.");
        }
        return elemData[index];
    }

    /**
     * @brief 获取末尾元素的引用
     * @return 最后一个元素
     */
    T& back() {
        if (elemSize == 0) {
            throw std::out_of_range("Vector is empty.");
        }
        return elemData[elemSize - 1];
    }

    /**
     * @brief 获取末尾元素的常引用
     * @return 最后一个元素
     */
    const T& back() const {
        if (elemSize == 0) {
            throw std::out_of_range("Vector is empty.");
        }
        return elemData[elemSize - 1];
    }

    /**
     * @brief 在指定下标处插入元素，后续元素依次后移一位
     * 为什么必须从后往前搬移？
     * 如果从前向后搬移，会把还没有来得及移动的后一位元素直接覆盖掉；
     * 从末尾开始往后腾位置，才能保证原有数据不丢失。
     * @param index 插入位置（0 <= index <= size()）
     * @param value 要插入的新值
     */
    void insert(int index, const T& value) {
        if (index < 0 || index > elemSize) {
            throw std::out_of_range("Vector insert index out of range.");
        }
        expandCapacity();
        for (int i = elemSize; i > index; --i) {
            elemData[i] = std::move(elemData[i - 1]);
        }
        elemData[index] = value;
        ++elemSize;
    }

    /**
     * @brief 在向量尾部追加一个元素
     * @param value 要追加的值
     */
    void pushBack(const T& value) {
        expandCapacity();
        elemData[elemSize++] = value;
    }

    /**
     * @brief 删除指定下标处的元素，后续元素依次前移填补空缺
     * @param index 要删除的元素下标
     * @return 被删除的元素副本
     */
    T remove(int index) {
        if (index < 0 || index >= elemSize) {
            throw std::out_of_range("Vector remove index out of range.");
        }
        T removedValue = std::move(elemData[index]);
        // 从前往后覆盖移动，把后面的元素逐个向前拉一格
        for (int i = index; i < elemSize - 1; ++i) {
            elemData[i] = std::move(elemData[i + 1]);
        }
        --elemSize;
        shrinkCapacity();
        return removedValue;
    }

    /**
     * @brief 弹出并删除最后一个元素
     * @return 被弹出的尾部元素
     */
    T popBack() {
        if (elemSize == 0) {
            throw std::out_of_range("Vector is empty, cannot popBack.");
        }
        T removedValue = std::move(elemData[elemSize - 1]);
        --elemSize;
        shrinkCapacity();
        return removedValue;
    }

    /**
     * @brief 顺序查找某个值的首次出现位置
     * @param target 要查找的目标值
     * @return 找到返回下标，未找到返回 -1
     */
    int find(const T& target) const {
        for (int i = 0; i < elemSize; ++i) {
            if (elemData[i] == target) {
                return i;
            }
        }
        return -1;
    }

    /**
     * @brief 清空所有元素（仅重置逻辑长度，保留已申请空间或缩容）
     */
    void clear() {
        elemSize = 0;
        shrinkCapacity();
    }
};

} // namespace mystl

#endif // MYSTL_VECTOR_HPP
