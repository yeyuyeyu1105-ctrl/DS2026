#include "../../mystl/binary_heap.hpp"
#include "../../mystl/bintree.hpp"
#include "../../mystl/bitmap.hpp"
#include "../../mystl/vector.hpp"

#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

struct HuffNode {
    char letter;
    int weight;

    HuffNode(char ch = '\0', int freq = 0) : letter(ch), weight(freq) {}
};

struct HuffItem {
    int weight;
    mystl::BinTree<HuffNode>* tree;

    HuffItem(int nodeWeight = 0, mystl::BinTree<HuffNode>* treePtr = nullptr)
        : weight(nodeWeight), tree(treePtr) {}
};

struct HuffCompare {
    bool operator()(const HuffItem& left, const HuffItem& right) const {
        return left.weight < right.weight;
    }
};

std::string cleanLetters(const std::string& text) {
    std::string result;
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(text[i]);
        if (std::isalpha(ch)) {
            result.push_back(static_cast<char>(std::tolower(ch)));
        }
    }
    return result;
}

void countFreq(const std::string& text, mystl::Vector<int>& freq) {
    freq = mystl::Vector<int>(26, 0);
    std::string cleaned = cleanLetters(text);
    for (std::size_t i = 0; i < cleaned.size(); ++i) {
        ++freq[cleaned[i] - 'a'];
    }
}

mystl::BinTree<HuffNode>* buildTree(const mystl::Vector<int>& freq) {
    mystl::BinaryHeap<HuffItem, HuffCompare> minHeap;

    for (int i = 0; i < 26; ++i) {
        if (freq[i] > 0) {
            auto* singleTree = new mystl::BinTree<HuffNode>();
            singleTree->insertAsRoot(HuffNode(static_cast<char>('a' + i), freq[i]));
            minHeap.push(HuffItem(freq[i], singleTree));
        }
    }

    if (minHeap.empty()) {
        return nullptr;
    }

    while (minHeap.size() > 1) {
        HuffItem leftItem = minHeap.pop();
        HuffItem rightItem = minHeap.pop();

        int sumWeight = leftItem.weight + rightItem.weight;
        auto* parentTree = new mystl::BinTree<HuffNode>();
        auto* root = parentTree->insertAsRoot(HuffNode('\0', sumWeight));
        parentTree->attachLeftSubtree(root, *leftItem.tree);
        parentTree->attachRightSubtree(root, *rightItem.tree);

        delete leftItem.tree;
        delete rightItem.tree;

        minHeap.push(HuffItem(sumWeight, parentTree));
    }

    return minHeap.pop().tree;
}

void makeCodes(const mystl::BinNode<HuffNode>* node,
               const std::string& code,
               mystl::Vector<std::string>& codeTable) {
    if (node == nullptr) {
        return;
    }
    if (node->isLeaf()) {
        codeTable[node->data.letter - 'a'] = code.empty() ? "0" : code;
        return;
    }
    makeCodes(node->leftChild, code + "0", codeTable);
    makeCodes(node->rightChild, code + "1", codeTable);
}

bool encodeText(const std::string& text,
                const mystl::Vector<std::string>& codeTable,
                mystl::Bitmap& bits,
                int& bitLen,
                std::string& errorMsg) {
    bits.resetAll();
    bitLen = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const std::string& code = codeTable[text[i] - 'a'];
        if (code.empty()) {
            errorMsg = std::string("码表未收录字母: ") + text[i];
            return false;
        }
        for (std::size_t j = 0; j < code.size(); ++j) {
            if (code[j] == '1') {
                bits.setBit(bitLen);
            } else {
                bits.clearBit(bitLen);
            }
            ++bitLen;
        }
    }
    return true;
}

std::string decodeBits(const mystl::BinTree<HuffNode>* tree,
                       const mystl::Bitmap& bits,
                       int bitLen) {
    std::string result;
    const mystl::BinNode<HuffNode>* root = tree->root();
    if (root->isLeaf()) {
        result.assign(bitLen, root->data.letter);
        return result;
    }

    const mystl::BinNode<HuffNode>* cur = root;
    for (int i = 0; i < bitLen; ++i) {
        cur = bits.testBit(i) ? cur->rightChild : cur->leftChild;
        if (cur->isLeaf()) {
            result.push_back(cur->data.letter);
            cur = root;
        }
    }
    return result;
}

void runCase(const std::string& title, const mystl::Vector<int>& freq, const std::string& rawText) {
    std::cout << "\n--- " << title << " ---\n";
    mystl::BinTree<HuffNode>* tree = buildTree(freq);
    if (tree == nullptr) {
        std::cout << "空语料，无法建树\n";
        return;
    }

    mystl::Vector<std::string> codeTable(26, "");
    makeCodes(tree->root(), "", codeTable);

    for (int i = 0; i < 26; ++i) {
        if (freq[i] > 0) {
            std::cout << static_cast<char>('a' + i) << " " << freq[i] << " " << codeTable[i] << "\n";
        }
    }

    std::string cleaned = cleanLetters(rawText);
    mystl::Bitmap bits(64);
    int bitLen = 0;
    std::string errorMsg;

    if (!encodeText(cleaned, codeTable, bits, bitLen, errorMsg)) {
        std::cout << errorMsg << "\n";
        delete tree;
        return;
    }

    std::string decoded = decodeBits(tree, bits, bitLen);
    std::string bitStr = bits.toString(bitLen);
    if (bitLen > 64) {
        bitStr = bitStr.substr(0, 64) + "...";
    }
    std::cout << "编码位串: " << bitStr << "\n";
    std::cout << "有效位数: " << bitLen << "\n";
    if (decoded.size() > 64) {
        std::cout << "解码文本: " << decoded.substr(0, 64) << "...\n";
    } else {
        std::cout << "解码文本: " << decoded << "\n";
    }
    std::cout << "校验: " << (decoded == cleaned ? "一致" : "不一致") << "\n";

    delete tree;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    mystl::Vector<int> freq;

    countFreq("aaabbc", freq);
    runCase("aaabbc", freq, "aaabbc");

    countFreq("aaaa", freq);
    runCase("单字母 aaaa", freq, "aa");

    countFreq("12345", freq);
    runCase("空语料", freq, "abc");

    countFreq("aaabbc", freq);
    runCase("未收录字母", freq, "az");

    std::ifstream trainFile("exp/exp2/data/training_letters.txt");
    if (trainFile.is_open()) {
        std::ostringstream oss;
        oss << trainFile.rdbuf();
        countFreq(oss.str(), freq);
        runCase("training_letters.txt", freq, oss.str());
    }

    std::ifstream avalonFile("exp/exp2/data/avalon_frequencies.txt");
    if (avalonFile.is_open()) {
        freq = mystl::Vector<int>(26, 0);
        char ch = '\0';
        int count = 0;
        while (avalonFile >> ch >> count) {
            if (ch >= 'a' && ch <= 'z') {
                freq[ch - 'a'] = count;
            }
        }
        runCase("演讲码表 Dream!", freq, "Dream!");
    }

    std::string corpus;
    std::string target;
    while (true) {
        std::cout << "\n输入建树语料（quit 退出）> ";
        if (!std::getline(std::cin, corpus) || corpus == "quit") {
            break;
        }
        std::cout << "输入待编码文本> ";
        if (!std::getline(std::cin, target)) {
            break;
        }
        countFreq(corpus, freq);
        runCase("自定义", freq, target);
    }

    return 0;
}
