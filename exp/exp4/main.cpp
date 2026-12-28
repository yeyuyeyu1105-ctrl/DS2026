#include "../../mystl/vector.hpp"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

struct Record {
    int id;
    int station;
    int error;

    int absError() const {
        return error < 0 ? -error : error;
    }
};

struct SortStats {
    long long compCount = 0;
    long long moveCount = 0;
};

bool isLess(const Record& firstRec, const Record& secondRec, SortStats& stats) {
    ++stats.compCount;
    return firstRec.absError() < secondRec.absError();
}

void swapRec(Record& firstRec, Record& secondRec, SortStats& stats) {
    Record temp = firstRec;
    firstRec = secondRec;
    secondRec = temp;
    stats.moveCount += 3;
}

void printAbs(const mystl::Vector<Record>& records) {
    for (int i = 0; i < records.size(); ++i) {
        std::cout << records[i].absError();
        if (i + 1 < records.size()) {
            std::cout << " ";
        }
    }
    std::cout << "\n";
}

void insertionSort(mystl::Vector<Record>& records, SortStats& stats) {
    for (int i = 1; i < records.size(); ++i) {
        Record key = records[i];
        ++stats.moveCount;
        int j = i - 1;
        while (j >= 0 && isLess(key, records[j], stats)) {
            records[j + 1] = records[j];
            ++stats.moveCount;
            --j;
        }
        records[j + 1] = key;
        ++stats.moveCount;
    }
}

void shellSort(mystl::Vector<Record>& records, SortStats& stats, bool showPasses = false) {
    int count = records.size();
    int gap = 1;
    while (gap * 2 + 1 < count) {
        gap = gap * 2 + 1;
    }
    while (gap >= 1) {
        for (int i = gap; i < count; ++i) {
            Record key = records[i];
            ++stats.moveCount;
            int j = i - gap;
            while (j >= 0 && isLess(key, records[j], stats)) {
                records[j + gap] = records[j];
                ++stats.moveCount;
                j -= gap;
            }
            records[j + gap] = key;
            ++stats.moveCount;
        }
        if (showPasses) {
            std::cout << "gap=" << gap << ": ";
            printAbs(records);
        }
        gap = (gap - 1) / 2;
    }
}

void quickSortPart(mystl::Vector<Record>& records, int left, int right, SortStats& stats) {
    if (left >= right) {
        return;
    }
    Record pivot = records[left + (right - left) / 2];
    int i = left;
    int j = right;
    while (i <= j) {
        while (isLess(records[i], pivot, stats)) {
            ++i;
        }
        while (isLess(pivot, records[j], stats)) {
            --j;
        }
        if (i <= j) {
            if (i != j) {
                swapRec(records[i], records[j], stats);
            }
            ++i;
            --j;
        }
    }
    if (left < j) {
        quickSortPart(records, left, j, stats);
    }
    if (i < right) {
        quickSortPart(records, i, right, stats);
    }
}

void quickSort(mystl::Vector<Record>& records, SortStats& stats) {
    if (records.size() > 1) {
        quickSortPart(records, 0, records.size() - 1, stats);
    }
}

void mergeSortPart(mystl::Vector<Record>& records,
                   mystl::Vector<Record>& buffer,
                   int left,
                   int right,
                   SortStats& stats) {
    if (left >= right) {
        return;
    }
    int mid = left + (right - left) / 2;
    mergeSortPart(records, buffer, left, mid, stats);
    mergeSortPart(records, buffer, mid + 1, right, stats);

    int i = left;
    int j = mid + 1;
    int out = left;
    while (i <= mid && j <= right) {
        if (!isLess(records[j], records[i], stats)) {
            buffer[out++] = records[i++];
        } else {
            buffer[out++] = records[j++];
        }
        ++stats.moveCount;
    }
    while (i <= mid) {
        buffer[out++] = records[i++];
        ++stats.moveCount;
    }
    while (j <= right) {
        buffer[out++] = records[j++];
        ++stats.moveCount;
    }
    for (int k = left; k <= right; ++k) {
        records[k] = buffer[k];
        ++stats.moveCount;
    }
}

void mergeSort(mystl::Vector<Record>& records, SortStats& stats) {
    if (records.size() <= 1) {
        return;
    }
    mystl::Vector<Record> buffer(records.size(), Record{0, 0, 0});
    mergeSortPart(records, buffer, 0, records.size() - 1, stats);
}

void siftDown(mystl::Vector<Record>& records, int heapSize, int root, SortStats& stats) {
    int parent = root;
    while (true) {
        int leftChild = parent * 2 + 1;
        if (leftChild >= heapSize) {
            break;
        }
        int largest = leftChild;
        int rightChild = leftChild + 1;
        if (rightChild < heapSize && isLess(records[largest], records[rightChild], stats)) {
            largest = rightChild;
        }
        if (!isLess(records[parent], records[largest], stats)) {
            break;
        }
        swapRec(records[parent], records[largest], stats);
        parent = largest;
    }
}

void heapSort(mystl::Vector<Record>& records, SortStats& stats) {
    int count = records.size();
    for (int i = count / 2 - 1; i >= 0; --i) {
        siftDown(records, count, i, stats);
    }
    for (int end = count - 1; end > 0; --end) {
        swapRec(records[0], records[end], stats);
        siftDown(records, end, 0, stats);
    }
}

void printStats(const mystl::Vector<Record>& sorted) {
    int count = sorted.size();
    if (count == 0) {
        return;
    }
    int idx50 = static_cast<int>(std::ceil(0.50 * count)) - 1;
    int idx95 = static_cast<int>(std::ceil(0.95 * count)) - 1;
    int idx99 = static_cast<int>(std::ceil(0.99 * count)) - 1;
    long long outCount = 0;
    for (int i = 0; i < count; ++i) {
        if (sorted[i].absError() > 100) {
            ++outCount;
        }
    }
    std::cout << "P50=" << sorted[idx50].absError()
              << " P95=" << sorted[idx95].absError()
              << " P99=" << sorted[idx99].absError()
              << " MAX=" << sorted[count - 1].absError()
              << " OUT=" << outCount << "\n";
}

bool loadRecords(const std::string& filePath, mystl::Vector<Record>& records) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    int count = 0;
    if (!(file >> count)) {
        return false;
    }
    records.clear();
    for (int i = 0; i < count; ++i) {
        Record rec{0, 0, 0};
        file >> rec.id >> rec.station >> rec.error;
        records.pushBack(rec);
    }
    return true;
}

template <typename SortFunc>
void runOnce(const std::string& name, const mystl::Vector<Record>& raw, SortFunc func) {
    mystl::Vector<Record> copy = raw;
    SortStats stats;
    auto t1 = std::chrono::steady_clock::now();
    func(copy, stats);
    auto t2 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t2 - t1).count();
    std::cout << name << ": " << ms << " ms, 比较=" << stats.compCount << ", 搬移=" << stats.moveCount << "\n";
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    int sampleErrors[8] = {8, -1, 7, -2, 6, -3, 5, -4};
    mystl::Vector<Record> demo;
    for (int i = 0; i < 8; ++i) {
        demo.pushBack(Record{i + 1, i + 1, sampleErrors[i]});
    }

    std::cout << "=== 8 条记录希尔排序过程 ===\n";
    std::cout << "原始: ";
    printAbs(demo);
    SortStats shellStats;
    mystl::Vector<Record> shellCopy = demo;
    shellSort(shellCopy, shellStats, true);
    printStats(shellCopy);

    std::cout << "\n=== 算法对比 ===\n";
    mystl::Vector<Record> target = demo;
    if (argc >= 2) {
        loadRecords(argv[1], target);
    } else if (std::filesystem::exists("exp/exp4/data/readings_demo.txt")) {
        loadRecords("exp/exp4/data/readings_demo.txt", target);
    }

    if (target.size() <= 20000) {
        runOnce("插入排序", target, insertionSort);
    }
    runOnce("希尔排序", target, [](mystl::Vector<Record>& data, SortStats& st) { shellSort(data, st, false); });
    runOnce("快速排序", target, quickSort);
    runOnce("归并排序", target, mergeSort);
    runOnce("堆排序", target, heapSort);

    SortStats finalStats;
    quickSort(target, finalStats);
    printStats(target);

    return 0;
}
