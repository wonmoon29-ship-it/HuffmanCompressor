#ifndef COMMON_H
#define COMMON_H

/* ==================================================================
 * 引入标准库与系统库
 * stdio.h, stdlib.h: 基础输入输出与内存管理
 * windows.h: 用于目录遍历、文件属性获取及控制台设置
 * ================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <windows.h>
#include <time.h>

/* ==================================================================
 * 核心参数配置 (Configuration Macros)
 * ================================================================== */

// 字符集大小：256 (覆盖标准 ASCII 及扩展 ASCII，处理二进制字节流)
#define MAX_SYMBOLS 256

// 文件魔数 (File Magic Number)：用于识别本程序生成的压缩文件
#define MAGIC_NUMBER "HUF"

// 块标识符 (Block Magic)：用于分块压缩中识别每个数据块的起始
#define BLOCK_MAGIC "BLK"

// 分块大小：64MB
// 策略：将超大文件切分为独立块处理，防止内存溢出，实现对 GB 级文件的支持
#define CHUNK_SIZE (64 * 1024 * 1024)

// 读写缓冲区大小：4MB
// 策略：使用堆内存作为 I/O 缓冲，大幅减少磁盘系统调用次数，提升读写速度
#define READ_BUFFER_SIZE (4 * 1024 * 1024)

// 最大密钥长度
#define MAX_KEY_LEN 64

// 路径最大长度 (适配 Windows MAX_PATH)
#define CUSTOM_MAX_PATH 260

// 进度条更新间隔：每处理 1MB 更新一次控制台 UI，平衡性能与体验
#define PROGRESS_UPDATE_INTERVAL (1024 * 1024)

// 【安全性核心】密码校验特征码
// 策略：不再校验单字节，而是写入一段加密的长字符串。
// 解压时若解密出的特征码不匹配，则判定密码错误并立即终止，防止生成乱码文件。
#define KEY_CHECK_PAYLOAD "HUFFMAN_SECURE_VERIFY_V1"

/* ==================================================================
 * 数据结构定义 (Data Structures)
 * ================================================================== */

/**
 * @brief 哈夫曼树节点
 * 用于在构建阶段（Build Phase）生成哈夫曼树
 */
typedef struct Node {
    unsigned char ch;           // 字符值
    long long freq;             // 字符出现频率（权重）
    struct Node *left, *right;  // 左、右子节点指针
} Node;

/**
 * @brief 编码缓存表项
 * 用于压缩阶段（Compress Phase）快速查表
 * 避免重复遍历树结构，将时间复杂度降为 O(1)
 */
typedef struct {
    unsigned int code;          // 编码的整数表示 (足以容纳一般深度的树)
    int len;                    // 编码的位长 (Bit Length)
} HuffmanCodeCache;

/**
 * @brief 规范哈夫曼表项 (Canonical Entry)
 * 用于文件头存储
 * 策略：仅存储 (字符, 码长)，不存储树结构。
 * 解压时通过码长排序即可唯一重建哈夫曼树，极大地压缩了文件头体积。
 */
typedef struct {
    unsigned char sym;          // 字符
    unsigned char len;          // 码长
} CanonicalEntry;

/* ==================================================================
 * 全局变量声明 (Global Variables)
 * 定义在 file_ops.cpp 或 main.cpp 中，此处为外部引用
 * ================================================================== */

extern char encryption_key[MAX_KEY_LEN]; // 用户输入的加密/解密密钥
extern int key_length;                   // 密钥长度
extern int key_index;                    // 当前异或加密的索引位置

extern int g_print_coding_table;         // 标志位：是否在控制台打印编码简表
extern int g_export_details;             // 标志位：是否导出详细统计报告到文本文件

/* ==================================================================
 * 通用函数声明 (Function Prototypes)
 * ================================================================== */

/**
 * @brief 打印详细的性能分析报告
 * * @param old_file 原文件名（用于获取原始大小）
 * @param new_file 新文件名（用于获取压缩后大小）
 * @param time_sec 处理耗时（秒）
 * * 功能：计算压缩率、比特节省比、处理速度，并输出到控制台。
 */
void print_advanced_stats(const char *old_file, const char *new_file, double time_sec);

#endif // COMMON_H