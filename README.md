# DS2026
# DS2026 算法与数据结构课程实验

使用 **C++17** 完成自编数据结构库 `mystl/` 及四个课程实验应用。

## 目录结构

```text
DS2026/
├── README.md
├── mystl/                  # 自编数据结构库
└── exp/
    ├── exp1/               # 表达式计算器 (main.cpp, report.pdf)
    ├── exp2/               # Huffman 文本编解码 (main.cpp, report.pdf)
    ├── exp3/               # 中国计量大学校园导航 (main.cpp, report.pdf)
    └── exp4/               # 百万条计量检测记录排序 (main.cpp, report.pdf)
```

> 数据文件解压至 `exp/expN/data/`，仅提交源码、`README.md` 及报告，编译产物与运行输出留在本地。

## 环境与编译运行

- **运行方式**：从仓库根目录编译并运行

```bash
# exp1 表达式计算器


# exp2 Huffman 文本编解码


# exp3 校园导航


# exp4 计量检测记录排序

```

## 自编库 `mystl/` 清单与验证入口

- **基础结构**：向量、列表、栈（`exp1`）、队列（`exp3`）、位图（`exp2`）、二叉树（`exp2`）、图（`exp3`）
- **搜索树**：BST、AVL、伸展树、红黑树、B 树（验证入口：`待填写`）
- **字典**：散列表、跳表（验证入口：`待填写`）
- **优先级队列**：完全二叉堆（`exp2`、`exp4`）、左式堆（验证入口：`待填写`）