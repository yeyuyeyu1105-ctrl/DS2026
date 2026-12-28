#include "avl.hpp"
#include "binary_heap.hpp"
#include "bintree.hpp"
#include "bitmap.hpp"
#include "bst.hpp"
#include "btree.hpp"
#include "graph.hpp"
#include "hashtable.hpp"
#include "leftist_heap.hpp"
#include "list.hpp"
#include "queue.hpp"
#include "rbtree.hpp"
#include "skiplist.hpp"
#include "splay.hpp"
#include "stack.hpp"
#include "vector.hpp"

#include <cassert>
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

/**
 * @brief 验证 Vector、List、Stack、Queue 和 Bitmap 的基本操作与边界行为
 */
void verifyLinearAndBitmap() {
    mystl::Vector<int> vec;
    for (int i = 0; i < 20; ++i) {
        vec.pushBack(i * 10);
    }
    assert(vec.size() == 20);
    assert(vec[5] == 50);
    vec.insert(1, 999);
    assert(vec[1] == 999);
    assert(vec.remove(1) == 999);
    assert(vec.size() == 20);

    mystl::List<std::string> strList;
    strList.pushBack("alpha");
    strList.pushFront("start");
    strList.pushBack("end");
    assert(strList.size() == 3);
    assert(strList.popFront() == "start");
    assert(strList.popBack() == "end");
    assert(strList.front() == "alpha");

    mystl::Stack<int> numStack;
    numStack.push(1);
    numStack.push(2);
    numStack.push(3);
    assert(numStack.top() == 3);
    assert(numStack.pop() == 3);
    assert(numStack.pop() == 2);
    assert(numStack.size() == 1);

    mystl::Queue<int> numQueue;
    numQueue.enqueue(10);
    numQueue.enqueue(20);
    numQueue.enqueue(30);
    assert(numQueue.dequeue() == 10);
    assert(numQueue.front() == 20);
    assert(numQueue.size() == 2);

    mystl::Bitmap bits(16);
    bits.setBit(0);
    bits.setBit(3);
    bits.setBit(100); // 触发自动扩容
    assert(bits.testBit(0) && bits.testBit(3) && bits.testBit(100));
    assert(!bits.testBit(1));
    bits.clearBit(3);
    assert(!bits.testBit(3));
    assert(bits.toString(4) == "1000");
}

/**
 * @brief 验证 BinTree 与 GraphMatrix / GraphList（包含 BFS 和 Dijkstra）
 */
void verifyTreeAndGraph() {
    mystl::BinTree<char> leftSubtree;
    leftSubtree.insertAsRoot('B');
    mystl::BinTree<char> rightSubtree;
    rightSubtree.insertAsRoot('C');

    mystl::BinTree<char> mainTree;
    mystl::BinNode<char>* root = mainTree.insertAsRoot('A');
    mainTree.attachLeftSubtree(root, leftSubtree);
    mainTree.attachRightSubtree(root, rightSubtree);
    assert(mainTree.size() == 3);
    assert(leftSubtree.empty() && rightSubtree.empty());

    std::string levelSeq;
    mainTree.traverseLevelOrder([&](char ch) {
        levelSeq.push_back(ch);
    });
    assert(levelSeq == "ABC");

    mystl::GraphMatrix<std::string, int> graph;
    int idx0 = graph.insertVertex("A");
    int idx1 = graph.insertVertex("B");
    int idx2 = graph.insertVertex("C");
    graph.insertEdge(idx0, idx1, 100);
    graph.insertEdge(idx1, idx2, 50);
    graph.insertEdge(idx0, idx2, 300);

    mystl::Vector<int> bfsParent;
    int hops = graph.bfsShortestHops(idx0, idx2, bfsParent);
    assert(hops == 1); // 直连 A->C 只需 1 段

    mystl::Vector<int> dist;
    mystl::Vector<int> dijkParent;
    graph.dijkstraShortestPath(idx0, dist, dijkParent);
    assert(dist[idx2] == 150); // A->B->C 距离 150 更短

    graph.setEdgeActive(idx0, idx1, false); // 封闭 A-B
    graph.dijkstraShortestPath(idx0, dist, dijkParent);
    assert(dist[idx2] == 300); // 改走直连 A->C

    mystl::GraphList<std::string, int> adjListGraph;
    int v0 = adjListGraph.insertVertex("X");
    int v1 = adjListGraph.insertVertex("Y");
    adjListGraph.insertEdge(v0, v1, 42);
    assert(adjListGraph.neighborsOf(v0).size() == 1);
}

/**
 * @brief 验证 5 种搜索树（BST、AVL、Splay、RBTree、BTree）的插入、查找与删除
 */
void verifySearchTrees() {
    mystl::BST<int> bst;
    mystl::AVLTree<int> avl;
    mystl::SplayTree<int> splay;
    mystl::RedBlackTree<int> rbtree;
    mystl::BTree<int> btree(4);

    int sampleValues[] = {15, 6, 23, 4, 7, 71, 5, 50, 1, 9, 12, 30};
    for (int value : sampleValues) {
        bst.insert(value);
        avl.insert(value);
        splay.insert(value);
        rbtree.insert(value);
        btree.insert(value);
    }

    assert(bst.size() == 12 && avl.size() == 12 && splay.size() == 12 &&
           rbtree.size() == 12 && btree.size() == 12);
    assert(avl.contains(50) && splay.contains(4) && rbtree.contains(71) && btree.contains(12));

    // 删除部分节点并校验剩余查找
    int removeTargets[] = {15, 4, 71, 12};
    for (int target : removeTargets) {
        assert(bst.remove(target));
        assert(avl.remove(target));
        assert(splay.remove(target));
        assert(rbtree.remove(target));
        assert(btree.remove(target));
    }

    assert(bst.size() == 8 && avl.size() == 8 && splay.size() == 8 &&
           rbtree.size() == 8 && btree.size() == 8);
    assert(!avl.contains(15) && avl.contains(50));
    assert(!rbtree.contains(71) && rbtree.contains(30));
    assert(!btree.contains(4) && btree.contains(23));
}

/**
 * @brief 验证字典（HashTable、SkipList）与优先级队列（BinaryHeap、LeftistHeap）
 */
void verifyDictAndHeaps() {
    mystl::HashTable<std::string, int> hashMap;
    hashMap.put("apple", 3);
    hashMap.put("banana", 5);
    hashMap.put("apple", 8); // 覆盖更新
    assert(hashMap.size() == 2);
    assert(*hashMap.get("apple") == 8);
    assert(hashMap.remove("apple"));
    assert(!hashMap.contains("apple"));
    assert(*hashMap.get("banana") == 5);

    mystl::SkipList<int, std::string> skipList;
    for (int i = 100; i >= 1; --i) {
        skipList.put(i, "val_" + std::to_string(i));
    }
    assert(skipList.size() == 100);
    assert(*skipList.get(42) == "val_42");
    assert(skipList.remove(42));
    assert(!skipList.contains(42));

    mystl::Vector<int> rawItems;
    rawItems.pushBack(40);
    rawItems.pushBack(10);
    rawItems.pushBack(30);
    rawItems.pushBack(20);
    mystl::BinaryHeap<int> minHeap(rawItems);
    assert(minHeap.pop() == 10);
    assert(minHeap.pop() == 20);
    minHeap.push(5);
    assert(minHeap.pop() == 5);

    mystl::LeftistHeap<int> heapOne;
    heapOne.push(25);
    heapOne.push(8);
    mystl::LeftistHeap<int> heapTwo;
    heapTwo.push(15);
    heapTwo.push(3);
    heapOne.mergeWith(heapTwo);
    assert(heapTwo.empty());
    assert(heapOne.size() == 4);
    assert(heapOne.pop() == 3);
    assert(heapOne.pop() == 8);
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    verifyLinearAndBitmap();
    verifyTreeAndGraph();
    verifySearchTrees();
    verifyDictAndHeaps();

    std::cout << "[mystl 验证通过] 全部 16 个自编数据结构均已通过单元测试！" << std::endl;
    return 0;
}
