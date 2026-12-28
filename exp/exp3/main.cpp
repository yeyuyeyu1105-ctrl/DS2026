#include "../../mystl/graph.hpp"
#include "../../mystl/hashtable.hpp"
#include "../../mystl/stack.hpp"
#include "../../mystl/vector.hpp"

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

struct Place {
    std::string code;
    std::string name;

    Place(const std::string& placeCode = "", const std::string& placeName = "")
        : code(placeCode), name(placeName) {}
};

mystl::GraphMatrix<Place, int> campusGraph;
mystl::HashTable<std::string, int> codeMap;

void addPlace(const std::string& code, const std::string& name) {
    int idx = campusGraph.insertVertex(Place(code, name));
    codeMap.put(code, idx);
}

void addRoad(const std::string& fromCode, const std::string& toCode, int dist) {
    const int* fromIdx = codeMap.get(fromCode);
    const int* toIdx = codeMap.get(toCode);
    if (fromIdx != nullptr && toIdx != nullptr) {
        campusGraph.insertEdge(*fromIdx, *toIdx, dist, true);
    }
}

void loadDemoMap() {
    campusGraph = mystl::GraphMatrix<Place, int>();
    codeMap = mystl::HashTable<std::string, int>();

    addPlace("01", "西区正门");
    addPlace("02", "明德南楼");
    addPlace("04", "明德广场");
    addPlace("06", "翔宇楼");
    addPlace("08", "逸夫图书馆");
    addPlace("09", "方圆广场");
    addPlace("30", "北侧路口");
    addPlace("15", "孤立测试点");

    addRoad("01", "06", 100);
    addRoad("06", "08", 340);
    addRoad("01", "09", 110);
    addRoad("09", "30", 100);
    addRoad("30", "08", 100);
    addRoad("01", "02", 60);
    addRoad("02", "04", 65);
    addRoad("04", "09", 60);
}

bool loadMapFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    int vertexNum = 0;
    int edgeNum = 0;
    if (!(file >> vertexNum >> edgeNum)) {
        return false;
    }

    campusGraph = mystl::GraphMatrix<Place, int>();
    codeMap = mystl::HashTable<std::string, int>();

    for (int i = 0; i < vertexNum; ++i) {
        std::string code;
        std::string name;
        file >> code >> name;
        addPlace(code, name);
    }
    for (int i = 0; i < edgeNum; ++i) {
        std::string fromCode;
        std::string toCode;
        int dist = 0;
        file >> fromCode >> toCode >> dist;
        addRoad(fromCode, toCode, dist);
    }
    return true;
}

bool buildPath(const mystl::Vector<int>& parent, int startIdx, int endIdx, mystl::Vector<int>& path) {
    path.clear();
    if (startIdx == endIdx) {
        path.pushBack(startIdx);
        return true;
    }
    if (parent[endIdx] == -1) {
        return false;
    }

    mystl::Stack<int> rev;
    for (int cur = endIdx; cur != -1; cur = parent[cur]) {
        rev.push(cur);
        if (cur == startIdx) {
            break;
        }
    }
    while (!rev.empty()) {
        path.pushBack(rev.pop());
    }
    return true;
}

void printPath(const mystl::Vector<int>& path, int totalDist) {
    for (int i = 0; i < path.size(); ++i) {
        const Place& place = campusGraph.vertexAt(path[i]);
        std::cout << place.code << " " << place.name;
        if (i + 1 < path.size()) {
            std::cout << " -> ";
        }
    }
    std::cout << "，" << (path.size() - 1) << " 段、" << totalDist << " 米\n";
}

void runBfs(const std::string& startCode, const std::string& endCode) {
    const int* startIdx = codeMap.get(startCode);
    const int* endIdx = codeMap.get(endCode);
    if (startIdx == nullptr || endIdx == nullptr) {
        std::cout << "无效地点编号\n";
        return;
    }
    if (*startIdx == *endIdx) {
        mystl::Vector<int> singlePath(1, *startIdx);
        printPath(singlePath, 0);
        return;
    }

    mystl::Vector<int> parent;
    int hops = campusGraph.bfsShortestHops(*startIdx, *endIdx, parent);
    if (hops < 0) {
        std::cout << startCode << " -> " << endCode << " 不可达\n";
        return;
    }

    mystl::Vector<int> path;
    buildPath(parent, *startIdx, *endIdx, path);
    int totalDist = 0;
    for (int i = 0; i + 1 < path.size(); ++i) {
        totalDist += campusGraph.edgeWeight(path[i], path[i + 1]);
    }
    printPath(path, totalDist);
}

void runDijkstra(const std::string& startCode, const std::string& endCode, const std::string& viaCode = "") {
    const int* startIdx = codeMap.get(startCode);
    const int* endIdx = codeMap.get(endCode);
    if (startIdx == nullptr || endIdx == nullptr) {
        std::cout << "无效地点编号\n";
        return;
    }

    const int inf = mystl::GraphMatrix<Place, int>::INF_WEIGHT;
    if (viaCode.empty()) {
        if (*startIdx == *endIdx) {
            mystl::Vector<int> singlePath(1, *startIdx);
            printPath(singlePath, 0);
            return;
        }
        mystl::Vector<int> dist;
        mystl::Vector<int> parent;
        campusGraph.dijkstraShortestPath(*startIdx, dist, parent);
        if (dist[*endIdx] >= inf) {
            std::cout << startCode << " -> " << endCode << " 不可达\n";
            return;
        }
        mystl::Vector<int> path;
        buildPath(parent, *startIdx, *endIdx, path);
        printPath(path, dist[*endIdx]);
        return;
    }

    const int* viaIdx = codeMap.get(viaCode);
    if (viaIdx == nullptr) {
        std::cout << "无效经停点编号\n";
        return;
    }

    mystl::Vector<int> dist1;
    mystl::Vector<int> parent1;
    mystl::Vector<int> dist2;
    mystl::Vector<int> parent2;
    campusGraph.dijkstraShortestPath(*startIdx, dist1, parent1);
    campusGraph.dijkstraShortestPath(*viaIdx, dist2, parent2);

    if (dist1[*viaIdx] >= inf || dist2[*endIdx] >= inf) {
        std::cout << "经停路线不可达\n";
        return;
    }

    mystl::Vector<int> path1;
    mystl::Vector<int> path2;
    buildPath(parent1, *startIdx, *viaIdx, path1);
    buildPath(parent2, *viaIdx, *endIdx, path2);

    for (int i = 1; i < path2.size(); ++i) {
        path1.pushBack(path2[i]);
    }
    printPath(path1, dist1[*viaIdx] + dist2[*endIdx]);
}

void setRoad(const std::string& fromCode, const std::string& toCode, bool active) {
    const int* fromIdx = codeMap.get(fromCode);
    const int* toIdx = codeMap.get(toCode);
    if (fromIdx == nullptr || toIdx == nullptr) {
        std::cout << "无效地点编号\n";
        return;
    }
    if (!campusGraph.setEdgeActive(*fromIdx, *toIdx, active, true)) {
        std::cout << "道路不存在\n";
        return;
    }
    std::cout << fromCode << "-" << toCode << (active ? " 已恢复\n" : " 已封闭\n");
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::string path = (argc >= 2) ? argv[1] : "exp/exp3/data/campus_map.txt";
    if (!loadMapFile(path)) {
        loadDemoMap();
    }

    std::cout << "=== 演示样例 ===\n";
    runBfs("01", "08");
    runDijkstra("01", "08");
    runDijkstra("01", "08", "02");
    setRoad("09", "30", false);
    runDijkstra("01", "08");
    setRoad("09", "30", true);
    runDijkstra("01", "08");
    runDijkstra("02", "02");
    runDijkstra("01", "99");
    runDijkstra("01", "15");

    std::cout << "\n指令: bfs/distance/close/open/quit\n";
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        std::istringstream iss(line);
        std::string cmd;
        if (!(iss >> cmd)) {
            continue;
        }
        if (cmd == "quit" || cmd == "exit") {
            break;
        } else if (cmd == "bfs") {
            std::string startCode;
            std::string endCode;
            if (iss >> startCode >> endCode) {
                runBfs(startCode, endCode);
            }
        } else if (cmd == "distance") {
            std::string startCode;
            std::string endCode;
            std::string viaCode;
            if (iss >> startCode >> endCode) {
                iss >> viaCode;
                runDijkstra(startCode, endCode, viaCode);
            }
        } else if (cmd == "close") {
            std::string fromCode;
            std::string toCode;
            if (iss >> fromCode >> toCode) {
                setRoad(fromCode, toCode, false);
            }
        } else if (cmd == "open") {
            std::string fromCode;
            std::string toCode;
            if (iss >> fromCode >> toCode) {
                setRoad(fromCode, toCode, true);
            }
        }
    }

    return 0;
}
