#ifndef FILE_OPS_H
#define FILE_OPS_H

#include "common.h"

/* ==================================================================
 * 文件操作与业务逻辑模块
 * 负责文件 I/O、分块处理、加密校验及批量任务调度
 * ================================================================== */

/**
 * @brief 分块压缩主函数 (Chunked Compression)
 * 实现策略：
 * 1. 分块处理：将大文件切分为固定大小 (CHUNK_SIZE)，独立建树压缩，支持超大文件。
 * 2. 双遍扫描：Pass 1 统计频率，Pass 2 写入数据。
 * 3. 结果输出：写入文件头、加密校验位、数据块。
 * * @param inputPath 源文件路径
 * @param outputPath 目标文件路径 (.huf)
 */
void compressFile_Chunked(const char* inputPath, const char* outputPath);

/**
 * @brief 分块解压主函数 (Chunked Decompression)
 * 实现策略：
 * 1. 安全校验：读取特征码并验证密码正确性。
 * 2. 绝对定位：利用块头中的 CompressedSize 进行 fseek 跳转，修正文件指针。
 * 3. 数据还原：根据重建的哈夫曼树解码比特流。
 * * @param inputPath 压缩文件路径
 * @param outputPath 还原的目标文件路径
 */
void decompressFile_Chunked(const char* inputPath, const char* outputPath);

/**
 * @brief 递归批量处理文件夹
 * 遍历指定目录，自动识别文件类型并调用压缩或解压函数。
 * * @param src 源文件夹路径
 * @param dst 目标文件夹路径
 * @param mode 操作模式 (1=压缩, 2=解压)
 */
void process_directory(const char* src, const char* dst, int mode);

/* ==================================================================
 * 辅助工具函数 (Helper Functions)
 * ================================================================== */

/**
 * @brief 重置加密密钥索引
 * 在处理新文件或新数据块之前调用，确保加密流同步。
 */
void reset_key_index();

/**
 * @brief 多字节异或加密/解密
 * 使用循环异或算法 (Cyclic XOR) 处理单个字节。
 * 若密钥长度为 N，则第 i 个字节使用 Key[i % N] 进行异或。
 * * @param byte 输入数据
 * @return 处理后的数据
 */
unsigned char xor_with_multi_key(unsigned char byte);

#endif // FILE_OPS_H