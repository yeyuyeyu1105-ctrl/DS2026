#ifndef MYSTL_GRAPH_HPP
#define MYSTL_GRAPH_HPP

#include "list.hpp"
#include "queue.hpp"
#include "vector.hpp"
#include <limits>
#include <stdexcept>

namespace mystl {

// ============================================================================
// 图结构：邻接矩阵实现 GraphMatrix（支撑实验三：中国计量大学校园导航）
// 为什么在顶点数较少（如 32 个地点）时选用邻接矩阵？
// 1. 邻接矩阵用二维数组 adjMatrix[u][v] 存边权，判断任意两点是否直连只需 O(1)。
// 2. 在实验三中需要支持“动态封路 / 恢复道路”，在矩阵中只需要把对应边标记为无效/有效，
//    不需要像邻接表那样去链表里查找删除，实现简洁且不易出错。
// ============================================================================
template <typename VertexType, typename WeightType = int>
class GraphMatrix {
public:
    static constexpr WeightType INF_WEIGHT = std::numeric_limits<WeightType>::max() / 4;

    struct EdgeCell {
        bool exists;       // 这条边是否存在于路网中
        bool isActive;     // 当前是否开放通行（支持封路与恢复）
        WeightType weight; // 边的权重（如距离米数）

        EdgeCell() : exists(false), isActive(false), weight(INF_WEIGHT) {}
    };

private:
    Vector<VertexType> vertices;            // 顶点数据列表
    Vector<Vector<EdgeCell>> adjMatrix;     // 二维邻接矩阵

public:
    /**
     * @brief 默认构造函数，创建空图
     */
    GraphMatrix() = default;

    /**
     * @brief 获取当前顶点数量
     * @return 顶点数
     */
    int vertexCount() const {
        return vertices.size();
    }

    /**
     * @brief 插入一个新顶点并自动扩展邻接矩阵的一行一列
     * @param vertexValue 顶点携带的数据（如地点编号和名称）
     * @return 新顶点的内部下标（从 0 开始）
     */
    int insertVertex(const VertexType& vertexValue) {
        int currentCount = vertices.size();
        // 原有每一行末尾增加一列
        for (int i = 0; i < currentCount; ++i) {
            adjMatrix[i].pushBack(EdgeCell());
        }
        // 新增一行，长度为 currentCount + 1
        Vector<EdgeCell> newRow(currentCount + 1, EdgeCell());
        adjMatrix.pushBack(newRow);
        vertices.pushBack(vertexValue);
        return currentCount;
    }

    /**
     * @brief 获取指定下标顶点的引用
     * @param vertexIndex 顶点下标
     * @return 顶点数据引用
     */
    VertexType& vertexAt(int vertexIndex) {
        return vertices.at(vertexIndex);
    }

    /**
     * @brief 获取指定下标顶点的常引用
     * @param vertexIndex 顶点下标
     * @return 顶点数据常引用
     */
    const VertexType& vertexAt(int vertexIndex) const {
        return vertices.at(vertexIndex);
    }

    /**
     * @brief 添加一条边（默认添加双向道路，即在矩阵的 [u][v] 和 [v][u] 同时写入）
     * @param fromIndex 起点下标
     * @param toIndex 终点下标
     * @param weight 边权（例如道路长度）
     * @param isUndirected 是否为无向边（双向通行）
     */
    void insertEdge(int fromIndex, int toIndex, WeightType weight, bool isUndirected = true) {
        int count = vertexCount();
        if (fromIndex < 0 || fromIndex >= count || toIndex < 0 || toIndex >= count) {
            throw std::out_of_range("GraphMatrix vertex index out of range.");
        }
        adjMatrix[fromIndex][toIndex].exists = true;
        adjMatrix[fromIndex][toIndex].isActive = true;
        adjMatrix[fromIndex][toIndex].weight = weight;

        if (isUndirected) {
            adjMatrix[toIndex][fromIndex].exists = true;
            adjMatrix[toIndex][fromIndex].isActive = true;
            adjMatrix[toIndex][fromIndex].weight = weight;
        }
    }

    /**
     * @brief 封闭或恢复指定道路（不删除边权，仅修改通行状态）
     * @param fromIndex 端点 A 下标
     * @param toIndex 端点 B 下标
     * @param active true 表示恢复通行，false 表示封闭
     * @param isUndirected 是否双向同步修改
     * @return 若该边存在并成功修改返回 true，若不存在该边返回 false
     */
    bool setEdgeActive(int fromIndex, int toIndex, bool active, bool isUndirected = true) {
        int count = vertexCount();
        if (fromIndex < 0 || fromIndex >= count || toIndex < 0 || toIndex >= count) {
            return false;
        }
        if (!adjMatrix[fromIndex][toIndex].exists) {
            return false;
        }
        adjMatrix[fromIndex][toIndex].isActive = active;
        if (isUndirected && adjMatrix[toIndex][fromIndex].exists) {
            adjMatrix[toIndex][fromIndex].isActive = active;
        }
        return true;
    }

    /**
     * @brief 判断两个顶点之间当前是否存在可通行的边
     * @param fromIndex 起点下标
     * @param toIndex 终点下标
     * @return 可通行返回 true，否则返回 false
     */
    bool hasActiveEdge(int fromIndex, int toIndex) const {
        return adjMatrix[fromIndex][toIndex].exists && adjMatrix[fromIndex][toIndex].isActive;
    }

    /**
     * @brief 获取两点间边权
     * @param fromIndex 起点下标
     * @param toIndex 终点下标
     * @return 边权值（不可通行返回 INF_WEIGHT）
     */
    WeightType edgeWeight(int fromIndex, int toIndex) const {
        if (!hasActiveEdge(fromIndex, toIndex)) {
            return INF_WEIGHT;
        }
        return adjMatrix[fromIndex][toIndex].weight;
    }

    /**
     * @brief 广度优先搜索（BFS）求解最少路段路径
     * 为什么 BFS 能找到“经过边数最少”的路径？
     * 因为 BFS 使用队列按“距离起点的跳数层数”由近到远一圈圈扩展，
     * 第一次摸到终点时所经过的层数必然是全局最小跳数！
     * @param startIndex 起点下标
     * @param targetIndex 终点下标
     * @param parentOut 输出数组：parentOut[v] 记录到达 v 的前驱顶点，用于还原路径
     * @return 最少路段数；若不可达则返回 -1
     */
    int bfsShortestHops(int startIndex, int targetIndex, Vector<int>& parentOut) const {
        int count = vertexCount();
        if (startIndex < 0 || startIndex >= count || targetIndex < 0 || targetIndex >= count) {
            return -1;
        }
        parentOut = Vector<int>(count, -1);
        Vector<int> hopDist(count, -1);
        Vector<bool> visited(count, false);

        Queue<int> bfsQueue;
        visited[startIndex] = true;
        hopDist[startIndex] = 0;
        bfsQueue.enqueue(startIndex);

        while (!bfsQueue.empty()) {
            int current = bfsQueue.dequeue();
            if (current == targetIndex) {
                return hopDist[targetIndex];
            }
            for (int nextVertex = 0; nextVertex < count; ++nextVertex) {
                if (!visited[nextVertex] && hasActiveEdge(current, nextVertex)) {
                    visited[nextVertex] = true;
                    hopDist[nextVertex] = hopDist[current] + 1;
                    parentOut[nextVertex] = current;
                    bfsQueue.enqueue(nextVertex);
                }
            }
        }
        return -1;
    }

    /**
     * @brief Dijkstra 算法求解单源最短加权路径（所有边权必须非负）
     * 核心贪心思想：把顶点分成“已确定最短距离（visited）”和“未确定”两组。
     * 每次从“未确定”中挑选当前距离起点最近的点 pivot 固定下来——因为后续绕道
     * 其他更远的点不可能变短（边权非负），所以 pivot 的最短距离已经绝对确定；
     * 接着用 pivot 去“松弛”它所有的邻接点。邻接矩阵版本时间复杂度为 O(V^2)。
     * @param startIndex 起点下标
     * @param distOut 输出数组：起点到各顶点的最短距离
     * @param parentOut 输出数组：各顶点的前驱顶点下标，用于还原完整路径
     */
    void dijkstraShortestPath(int startIndex, Vector<WeightType>& distOut, Vector<int>& parentOut) const {
        int count = vertexCount();
        if (startIndex < 0 || startIndex >= count) {
            throw std::out_of_range("Dijkstra start vertex index out of range.");
        }
        distOut = Vector<WeightType>(count, INF_WEIGHT);
        parentOut = Vector<int>(count, -1);
        Vector<bool> finalized(count, false);

        distOut[startIndex] = 0;

        for (int step = 0; step < count; ++step) {
            int pivot = -1;
            WeightType bestDist = INF_WEIGHT;
            for (int i = 0; i < count; ++i) {
                if (!finalized[i] && distOut[i] < bestDist) {
                    bestDist = distOut[i];
                    pivot = i;
                }
            }
            // 剩下的未访问顶点全不可达，提前结束
            if (pivot == -1) {
                break;
            }
            finalized[pivot] = true;

            for (int neighbor = 0; neighbor < count; ++neighbor) {
                if (!finalized[neighbor] && hasActiveEdge(pivot, neighbor)) {
                    WeightType candidateDist = distOut[pivot] + adjMatrix[pivot][neighbor].weight;
                    if (candidateDist < distOut[neighbor]) {
                        distOut[neighbor] = candidateDist;
                        parentOut[neighbor] = pivot;
                    }
                }
            }
        }
    }
};

// ============================================================================
// 图结构：邻接表实现 GraphList（支撑实验三选做：稀疏图空间优化与堆优化 Dijkstra）
// 当顶点数很多而边数较少（稀疏图）时，邻接矩阵会浪费大量 O(V^2) 空间；
// 邻接表只为真实存在的边分配空间，总空间复杂度降为 O(V + E)。
// ============================================================================
template <typename VertexType, typename WeightType = int>
class GraphList {
public:
    struct AdjEdge {
        int targetIndex;   // 边的终点下标
        WeightType weight; // 边权
        bool isActive;     // 是否开放通行

        explicit AdjEdge(int target = -1, WeightType edgeWeight = 0, bool active = true)
            : targetIndex(target), weight(edgeWeight), isActive(active) {}
    };

private:
    Vector<VertexType> vertices;     // 顶点列表
    Vector<List<AdjEdge>> adjLists;  // 每个顶点对应的出边链表

public:
    /**
     * @brief 默认构造函数
     */
    GraphList() = default;

    /**
     * @brief 获取顶点数
     * @return 顶点数
     */
    int vertexCount() const {
        return vertices.size();
    }

    /**
     * @brief 插入新顶点
     * @param vertexValue 顶点数据
     * @return 新顶点下标
     */
    int insertVertex(const VertexType& vertexValue) {
        vertices.pushBack(vertexValue);
        adjLists.pushBack(List<AdjEdge>());
        return vertices.size() - 1;
    }

    /**
     * @brief 获取顶点数据
     * @param vertexIndex 顶点下标
     * @return 顶点数据常引用
     */
    const VertexType& vertexAt(int vertexIndex) const {
        return vertices.at(vertexIndex);
    }

    /**
     * @brief 添加边（默认双向）
     * @param fromIndex 起点下标
     * @param toIndex 终点下标
     * @param weight 边权
     * @param isUndirected 是否无向边
     */
    void insertEdge(int fromIndex, int toIndex, WeightType weight, bool isUndirected = true) {
        int count = vertexCount();
        if (fromIndex < 0 || fromIndex >= count || toIndex < 0 || toIndex >= count) {
            throw std::out_of_range("GraphList vertex index out of range.");
        }
        adjLists[fromIndex].pushBack(AdjEdge(toIndex, weight, true));
        if (isUndirected) {
            adjLists[toIndex].pushBack(AdjEdge(fromIndex, weight, true));
        }
    }

    /**
     * @brief 获取顶点 vertexIndex 的出边链表（只读）
     * @param vertexIndex 顶点下标
     * @return 出边链表常引用
     */
    const List<AdjEdge>& neighborsOf(int vertexIndex) const {
        return adjLists.at(vertexIndex);
    }
};

} // namespace mystl

#endif // MYSTL_GRAPH_HPP
