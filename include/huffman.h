#ifndef HUFFMAN_H
#define HUFFMAN_H

#include "common.h"

/* ==================================================================
 * 哈夫曼树构建与编码生成模块
 * 负责核心算法实现：频率统计、建树、编码生成及树的销毁
 * ================================================================== */

/**
 * @brief 构建哈夫曼树 (Huffman Tree Construction)
 * 核心算法：使用贪心策略 (Greedy Strategy)。
 * 通过最小堆 (MinHeap) 不断合并频率最小的两个节点，直到堆中只剩根节点。
 * * @param freq 字符频率数组 (索引为 ASCII 码，值为出现次数)
 * @return Node* 哈夫曼树的根节点指针
 */
Node* buildHuffmanTree(long long freq[]);

/**
 * @brief 获取每个字符的编码长度
 * 遍历哈夫曼树，记录叶子节点的深度。
 * 在规范哈夫曼编码中，我们只需要知道“码长”，不需要具体的路径（0/1）。
 * * @param root 当前遍历的节点
 * @param len 当前深度 (初始调用为 0)
 * @param lens 输出数组：存储每个字符对应的码长
 */
void getCodeLens(Node* root, int len, int lens[]);

/**
 * @brief 生成规范哈夫曼编码 (Canonical Huffman Codes)
 * 算法优化：不依赖树的拓扑结构，仅根据码长生成编码。
 * 规则：
 * 1. 码长短的编码值小。
 * 2. 码长相同时，按字符 ASCII 值排序递增。
 * * @param lens 输入：每个字符的码长
 * @param cache 输出：生成的编码表 (Code & Length)
 */
void generateCanonicalCodes(int lens[], HuffmanCodeCache cache[]);

/**
 * @brief 重建哈夫曼树 (用于解压)
 * 从文件头读取规范编码表 (Char, Length)，在内存中还原哈夫曼树。
 * 这是解压过程的第一步，用于后续的比特流解码。
 * * @param in 输入文件流指针
 * @return Node* 重建后的哈夫曼树根节点
 */
Node* rebuildCanonicalTree(FILE* in);

/**
 * @brief 释放哈夫曼树内存
 * 使用后序遍历 (Post-order Traversal) 递归释放所有节点，防止内存泄漏。
 * * @param root 树根节点
 */
void free_tree(Node* root);

/**
 * @brief [可视化] 打印哈夫曼树结构
 * 在控制台以树状图形式递归打印树的层级结构，用于调试和演示。
 * * @param root 当前节点
 * @param prefix 用于缩进的前缀字符串
 * @param isLeft 是否为左子节点 (用于绘制树枝符号)
 * @param level 当前层级 (用于控制打印深度，防止刷屏)
 */
void print_tree_visual(Node* root, char* prefix, int isLeft, int level);

#endif // HUFFMAN_H