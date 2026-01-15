/**
 * @file file_ops.cpp
 * @brief 文件操作与业务逻辑实现层
 * 包含了分块压缩/解压、位流处理、加密校验、统计分析及文件导出等核心功能。
 */

#include "file_ops.h"
#include "huffman.h"

// =================================================================================
// 全局状态与统计 (Global State & Statistics)
// =================================================================================

/**
 * @brief 批量处理统计结构体
 * 用于在递归处理文件夹时汇总所有文件的处理结果
 */
typedef struct {
    int total_files;            // 处理文件总数
    int success_files;          // 成功处理数
    double total_time;          // 总耗时
    long long total_org_size;   // 总原始大小 (字节)
    long long total_comp_size;  // 总压缩后大小 (字节)
} BatchStats;

// 全局加密上下文
char encryption_key[MAX_KEY_LEN] = {0};
int key_length = 0;
int key_index = 0;

// 静态全局统计实例
static BatchStats g_stats = {0, 0, 0.0, 0, 0}; 

// 前置声明
int is_file(const char* path); 
int create_directory_recursive(const char* path);

// =================================================================================
// 工具函数 (Utility Functions)
// =================================================================================

// 重置加密索引，确保每次处理新块或新流时加密状态同步
void reset_key_index() { key_index = 0; }

/**
 * @brief 多字节循环异或加密 (Poly-alphabetic XOR Encryption)
 * @param byte 输入明文/密文字节
 * @return 输出密文/明文字节
 */
unsigned char xor_with_multi_key(unsigned char byte) {
    if(key_length == 0) return byte;
    unsigned char r = byte ^ encryption_key[key_index];
    key_index = (key_index + 1) % key_length; // 循环使用密钥
    return r;
}

// 重置批量统计数据
void reset_batch_stats() {
    g_stats.total_files = 0; g_stats.success_files = 0;
    g_stats.total_time = 0.0; g_stats.total_org_size = 0; g_stats.total_comp_size = 0;
}

// 打印批量处理结束后的总览报告
void print_batch_summary() {
    if (g_stats.total_files == 0) return;
    printf("\n============== 批量处理总览 ==============\n");
    printf("  处理文件总数:    %d\n", g_stats.total_files);
    printf("  成功文件数:      %d\n", g_stats.success_files);
    printf("  总耗时:          %.3f 秒\n", g_stats.total_time);
    
    if (g_stats.total_org_size > 0) {
        double ratio = (double)g_stats.total_comp_size / g_stats.total_org_size * 100.0;
        printf("  总原始大小:      %lld 字节\n", g_stats.total_org_size);
        printf("  总压缩后大小:    %lld 字节\n", g_stats.total_comp_size);
        printf("  平均压缩率:      %.2f%%\n", ratio);
        printf("  总节省空间:      %.2f%%\n", 100.0 - ratio);
    }
    printf("==========================================\n");
}

/**
 * @brief 生成安全的报告文件路径
 * 将源路径中的特殊字符（如 \ / :）替换为下划线，避免路径冲突
 */
void generate_safe_report_path(char* buffer, const char* originalPath, int blockId) {
    const char* reportDir = "huffman_reports";
    // 如果目录不存在则创建
    if (GetFileAttributesA(reportDir) == INVALID_FILE_ATTRIBUTES) {
        CreateDirectoryA(reportDir, NULL);
    }

    char safeName[CUSTOM_MAX_PATH];
    const char* fileNameStart = strrchr(originalPath, '\\');
    const char* fileNameStart2 = strrchr(originalPath, '/');
    const char* p = (fileNameStart > fileNameStart2) ? fileNameStart : fileNameStart2;
    
    if (p) strcpy(safeName, p + 1); 
    else strcpy(safeName, originalPath);

    sprintf(buffer, "%s\\%s_block%d_stats.txt", reportDir, safeName, blockId);
}

/**
 * @brief 导出详细统计信息到文本文件
 * 包含：性能分析、ASCII对比、字符频率直方图、完整编码表
 */
void export_statistics_to_file(const char* originalPath, int blockId, long long freq[], int lens[], HuffmanCodeCache codes[], 
                               long long originalSize, long long compressedSize, double timeSec) {
    if (!g_export_details) return;

    char filename[CUSTOM_MAX_PATH + 50];
    generate_safe_report_path(filename, originalPath, blockId);
    
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("  [警告] 无法创建统计文件: %s\n", filename);
        return;
    }

    double ratio = (originalSize > 0) ? ((double)compressedSize / originalSize * 100.0) : 0.0;
    long long ascii_bits = originalSize * 8;
    long long huffman_bits = compressedSize * 8; 

    // 1. 写入性能分析
    fprintf(fp, "========================================================\n");
    fprintf(fp, "   哈夫曼压缩统计报告 - %s (Block %d)\n", originalPath, blockId);
    fprintf(fp, "========================================================\n\n");
    
    fprintf(fp, "[1. 性能分析与比较]\n");
    fprintf(fp, "--------------------------------------------------------\n");
    fprintf(fp, "  原始文件大小:    %lld 字节\n", originalSize);
    fprintf(fp, "  压缩后大小:      %lld 字节\n", compressedSize);
    fprintf(fp, "  处理耗时:        %.3f 秒\n", timeSec);
    fprintf(fp, "--------------------------------------------------------\n");
    fprintf(fp, "  压缩率:          %.2f%% (越小越好)\n", ratio);
    fprintf(fp, "  节省空间:        %.2f%%\n", 100.0 - ratio);
    fprintf(fp, "--------------------------------------------------------\n");
    fprintf(fp, "  [编码效率对比]\n"); 
    fprintf(fp, "  定长编码(ASCII): %lld bits (假设8位/字符)\n", ascii_bits);
    fprintf(fp, "  哈夫曼编码:      %lld bits (含文件头)\n", huffman_bits);
    if(ascii_bits > 0)
        fprintf(fp, "  比特节省比:      %.2f%%\n", (1.0 - (double)huffman_bits/ascii_bits)*100);
    fprintf(fp, "========================================================\n\n");

    // 2. 写入直方图
    fprintf(fp, "[2. 字符频率分布 (按 ASCII 排序)]\n");
    fprintf(fp, "%-6s | %-6s | %-12s | %s\n", "Hex", "Char", "Frequency", "Histogram");
    fprintf(fp, "-------+--------+--------------+----------------------------------\n");
    
    long long maxFreq = 0;
    for(int i=0; i<256; ++i) if(freq[i] > maxFreq) maxFreq = freq[i];

    for(int i=0; i<256; ++i) {
        if (freq[i] > 0) {
            char viewChar = (i >= 32 && i <= 126) ? (char)i : ' ';
            int barLen = (maxFreq > 0) ? (int)((double)freq[i] / maxFreq * 40.0) : 0;
            if (barLen == 0 && freq[i] > 0) barLen = 1;

            fprintf(fp, "0x%02X   | %c      | %-12lld | ", i, viewChar, freq[i]);
            for(int k=0; k<barLen; ++k) fprintf(fp, "█");
            fprintf(fp, "\n");
        }
    }
    fprintf(fp, "\n");

    // 3. 写入完整编码表
    fprintf(fp, "[3. 完整哈夫曼编码表]\n");
    fprintf(fp, "%-6s | %-6s | %-6s | %-32s\n", "Hex", "Char", "Len", "Binary Code");
    fprintf(fp, "-------+--------+--------+----------------------------------\n");
    for(int i=0; i<256; ++i) {
        if (lens[i] > 0) {
            char viewChar = (i >= 32 && i <= 126) ? (char)i : ' ';
            char bin[64] = {0};
            unsigned int c = codes[i].code;
            for(int b=lens[i]-1; b>=0; --b) bin[lens[i]-1-b] = ((c>>b)&1) ? '1' : '0';
            fprintf(fp, "0x%02X   | %c      | %-6d | %s\n", i, viewChar, lens[i], bin);
        }
    }

    fclose(fp);
    printf("  [信息] 详细报告已导出: %s\n", filename);
}

// 在控制台打印高级统计信息
void print_advanced_stats(const char *old_file, const char *new_file, double time_sec) {
    FILE *f1 = fopen(old_file, "rb");
    FILE *f2 = fopen(new_file, "rb");
    if(!f1 || !f2) { 
        if(f1) fclose(f1); if(f2) fclose(f2);
        return; 
    }
    _fseeki64(f1, 0, SEEK_END); long long s1 = _ftelli64(f1);
    _fseeki64(f2, 0, SEEK_END); long long s2 = _ftelli64(f2);
    fclose(f1); fclose(f2);

    g_stats.total_files++;
    g_stats.success_files++;
    g_stats.total_time += time_sec;
    g_stats.total_org_size += s1;
    g_stats.total_comp_size += s2;

    double ratio = (s1 > 0) ? ((double)s2 / s1 * 100.0) : 0.0;
    long long ascii_bits = s1 * 8;
    long long huffman_bits = s2 * 8; 

    printf("\n============== 性能分析与比较报告 ==============\n");
    printf("1. 文件大小对比\n");
    printf("   原始文件大小:    %lld 字节\n", s1);
    printf("   压缩后文件大小:  %lld 字节\n", s2);
    printf("----------------------------------------------\n");
    printf("2. 压缩效率指标\n");
    printf("   压缩率:          %.2f%% (Target: <100%%)\n", ratio);
    printf("   空间节省:        %.2f%%\n", 100.0 - ratio);
    printf("----------------------------------------------\n");
    printf("3. 编码方案对比 (Fixed vs Huffman)\n");
    printf("   固定长度编码(8bit): %lld bits\n", ascii_bits);
    printf("   哈夫曼编码(变长):   %lld bits (含元数据)\n", huffman_bits);
    if(ascii_bits > 0)
        printf("   编码效率提升:       %.2f%%\n", (1.0 - (double)huffman_bits/ascii_bits)*100);
    printf("----------------------------------------------\n");
    printf("4. 时间消耗\n");
    printf("   本次操作耗时:       %.3f 秒\n", time_sec);
    printf("   平均处理速度:       %.2f MB/s\n", (s1 > 0 && time_sec > 0) ? (s1/1024.0/1024.0)/time_sec : 0.0);
    printf("==============================================\n");
}

// 打印紧凑型编码表预览 (控制台)
void print_coding_table_formatted(int blockId, int lens[], HuffmanCodeCache codes[]) {
    printf("\n>>> 块 %d 哈夫曼编码表 (Top 50 预览) <<<\n", blockId);
    printf("=================================================================================\n");
    int col = 0;
    int count = 0;
    for (int k = 0; k < 256; k++) {
        if (lens[k] > 0) {
            unsigned int c = codes[k].code;
            int l = codes[k].len;
            char bin[64] = {0};
            for(int b=l-1; b>=0; --b) bin[l-1-b] = ((c>>b)&1) ? '1' : '0';
            char viewChar = (k >= 32 && k <= 126) ? (char)k : '.';
            printf("[0x%02X %c]: %-14s  ", k, viewChar, bin);
            col++;
            count++;
            if (col % 3 == 0) printf("\n");
            
            if(count >= 50) { 
                if (col % 3 != 0) printf("\n");
                printf("... (更多内容请启用文件导出功能查看) ...\n");
                break;
            }
        }
    }
    if (count < 50 && col % 3 != 0) printf("\n");
    printf("=================================================================================\n");
}

// 控制台可视化的字符频率直方图
void print_frequency_chart(long long freq[]) {
    printf("\n>>> 字符频率分布直方图 (Top 10 高频字符) <<<\n");
    printf("----------------------------------------------------------------------\n");
    int indices[256];
    for(int i=0; i<256; ++i) indices[i] = i;
    // 简单排序找出 Top N
    for(int i=0; i<256-1; ++i) {
        for(int j=0; j<256-1-i; ++j) {
            if(freq[indices[j]] < freq[indices[j+1]]) {
                int temp = indices[j]; indices[j] = indices[j+1]; indices[j+1] = temp;
            }
        }
    }
    long long maxFreq = freq[indices[0]];
    if (maxFreq == 0) return;
    
    // 绘制直方图
    for(int i=0; i<10; ++i) {
        int idx = indices[i];
        if(freq[idx] == 0) break;
        char viewChar = (idx >= 32 && idx <= 126) ? (char)idx : '.';
        int barLen = (int)((double)freq[idx] / maxFreq * 50.0);
        if (idx < 32 || idx > 126) printf("0x%02X | ", idx); else printf("'%c'  | ", viewChar);
        for(int k=0; k<barLen; ++k) printf("█");
        printf(" (%lld)\n", freq[idx]);
    }
    printf("----------------------------------------------------------------------\n");
}

// 打印实时进度条
void print_progress(long long current, long long total, const char* prefix) {
    if (total <= 0) return;
    int barWidth = 30;
    float progress = (float)current / total;
    int pos = (int)(barWidth * progress);
    printf("\r%s [", prefix);
    for (int i = 0; i < barWidth; ++i) {
        if (i < pos) printf("=");
        else if (i == pos) printf(">");
        else printf(" ");
    }
    printf("] %d%% (%lld/%lld bytes)", (int)(progress * 100.0), current, total);
    fflush(stdout);
}

// =================================================================================
// 位操作与文件头写入 (Bit Manipulation & Header I/O)
// =================================================================================

/**
 * @brief 写入规范哈夫曼文件头
 * 策略：只写入 (Char, Length) 对，不写入树结构。
 * 配合 2 字节 Count，防止 256 个字符全满时溢出。
 */
void write_canonical_header(FILE* out, int lens[]) {
    int count = 0;
    for(int i=0; i<MAX_SYMBOLS; ++i) if(lens[i] > 0) count++;
    unsigned char countBytes[2];
    countBytes[0] = (count >> 8) & 0xFF;
    countBytes[1] = count & 0xFF;
    fwrite(countBytes, 1, 2, out);
    for(int i=0; i<MAX_SYMBOLS; ++i) {
        if(lens[i] > 0) {
            unsigned char ch = (unsigned char)i;
            unsigned char l = (unsigned char)lens[i];
            fwrite(&ch, 1, 1, out);
            fwrite(&l, 1, 1, out);
        }
    }
}

/**
 * @brief 写入单个比特
 * 使用 buffer 累积 8 个 bit 后再一次性写入文件，并进行异或加密
 */
void write_bit(FILE* out, int bit, unsigned char* buf, int* cnt) {
    *buf = (*buf << 1) | (bit & 1);
    (*cnt)++;
    if(*cnt == 8) {
        unsigned char b = xor_with_multi_key(*buf);
        fwrite(&b, 1, 1, out);
        *buf = 0; *cnt = 0;
    }
}

// 刷新缓冲区剩余的比特（补零并加密）
void flush_bit(FILE* out, unsigned char* buf, int* cnt) {
    if(*cnt > 0) {
        *buf <<= (8 - *cnt); // 填充低位
        unsigned char b = xor_with_multi_key(*buf);
        fwrite(&b, 1, 1, out);
        *buf = 0; *cnt = 0;
    }
}

// =================================================================================
// 核心压缩与解压逻辑 (Core Compression & Decompression)
// =================================================================================

/**
 * @brief 分块压缩主函数
 * 采用双遍扫描 (Two-Pass) 策略：
 * Pass 1: 统计频率 -> 建树 -> 生成编码
 * Pass 2: 再次读取 -> 编码 -> 写入
 */
void compressFile_Chunked(const char* inputPath, const char* outputPath) {
    // --- 1. 环境准备与文件初始化 ---
    FILE *in = fopen(inputPath, "rb");
    if(!in) { printf("错误：无法打开输入文件 %s\n", inputPath); return; }
    
    // 自动处理目标目录：如果路径包含文件夹则递归创建
    char outDir[CUSTOM_MAX_PATH];
    strcpy(outDir, outputPath);
    char* p = strrchr(outDir, '\\');
    if(p) { *p = '\0'; create_directory_recursive(outDir); }
    
    FILE *out = fopen(outputPath, "wb");
    if(!out) { fclose(in); printf("错误：无法创建输出文件 %s\n", outputPath); return; }

    // --- 2. 写入全局文件头 ---
    fwrite(MAGIC_NUMBER, 1, 3, out); // 写入 "HUF" 魔数
    _fseeki64(in, 0, SEEK_END);
    long long totalSize = _ftelli64(in); // 获取原始文件总大小
    _fseeki64(in, 0, SEEK_SET);
    fwrite(&totalSize, 8, 1, out);      // 写入 8 字节原始大小

    // --- 3. 写入密码校验特征块 (Security Payload) ---
    // 策略：使用用户密钥加密一段固定字符串，解压时若无法正确解出此字符串则判定密码错误
    reset_key_index();
    const char* checkStr = KEY_CHECK_PAYLOAD;
    size_t checkLen = strlen(checkStr);
    for (size_t i = 0; i < checkLen; i++) {
        unsigned char b = xor_with_multi_key((unsigned char)checkStr[i]);
        fputc(b, out);
    }
    reset_key_index(); // 重置索引，为后续数据加密做准备

    // --- 4. 分块压缩主循环 ---
    unsigned char* buffer = (unsigned char*)malloc(READ_BUFFER_SIZE); // 4MB 堆缓冲区
    long long processed = 0;   // 已处理总字节数
    long long remain = totalSize; 
    clock_t start = clock();   // 计时开始
    int blockIdx = 0;          // 当前块计数器
    int isLargeFile = (totalSize > 1024 * 1024); // 超过 1MB 定义为大文件，开启进度条

    while(remain > 0) {
        long long currentBlockSize = (remain > CHUNK_SIZE) ? CHUNK_SIZE : remain;
        long long blockStartPos = _ftelli64(in); // 记录当前块在原文件中的物理起始位置

        // === Pass 1: 统计频率与构建模型 ===
        long long freq[MAX_SYMBOLS] = {0};
        long long readTotal = 0;
        while(readTotal < currentBlockSize) {
            long long toRead = currentBlockSize - readTotal;
            if(toRead > READ_BUFFER_SIZE) toRead = READ_BUFFER_SIZE;
            size_t n = fread(buffer, 1, (size_t)toRead, in);
            if(n == 0) break;
            for(size_t i=0; i<n; ++i) freq[buffer[i]]++;
            readTotal += n;
            
            if(isLargeFile && (processed + readTotal) % PROGRESS_UPDATE_INTERVAL == 0) {
                print_progress(processed + readTotal, totalSize, "正在分析频率:");
            }
        }

        // 构建哈夫曼树
        Node* root = buildHuffmanTree(freq);
        HuffmanCodeCache codes[MAX_SYMBOLS] = {0};
        int lens[MAX_SYMBOLS] = {0};

        if(root) {
            // 生成码长表与规范化哈夫曼编码
            getCodeLens(root, 0, lens);
            generateCanonicalCodes(lens, codes);
            
            // 交互：控制台打印简易直方图与编码预览
            if (g_print_coding_table) {
                print_frequency_chart(freq);
                printf("\n>>> 哈夫曼树逻辑结构预览 (Top 4 层) <<<\n");
                char pref[256] = "";
                print_tree_visual(root, pref, 0, 0); // 哈夫曼树可视化调用
                print_coding_table_formatted(blockIdx + 1, lens, codes);
            }
        }

        // --- 5. 写入块元数据 (Block Header) ---
        fwrite(BLOCK_MAGIC, 1, 3, out);      // 写入 "BLK" 标识
        fwrite(&currentBlockSize, 8, 1, out); // 写入本块原始大小
        
        long long sizePos = _ftelli64(out);   // 记录位置，用于稍后回填压缩后大小
        long long placeHolder = 0;
        fwrite(&placeHolder, 8, 1, out);      // 占位符
        
        long long headerStartPos = _ftelli64(out); // 记录模型起始位置
        write_canonical_header(out, lens);    // 写入紧凑的规范化编码表

        // === Pass 2: 执行位流编码与数据加密 ===
        _fseeki64(in, blockStartPos, SEEK_SET); // 回退指针至块开头
        readTotal = 0;
        unsigned char bitBuf = 0; // 位缓冲区
        int bitCnt = 0;           // 位计数器
        reset_key_index();        // 每个块的加密流独立同步

        while(readTotal < currentBlockSize) {
            long long toRead = currentBlockSize - readTotal;
            if(toRead > READ_BUFFER_SIZE) toRead = READ_BUFFER_SIZE;
            size_t n = fread(buffer, 1, (size_t)toRead, in);
            for(size_t i=0; i<n; ++i) {
                unsigned char ch = buffer[i];
                if(lens[ch] == 0) continue;
                unsigned int c = codes[ch].code;
                int l = codes[ch].len;
                // 按位写入，内部自动执行 XOR 加密
                for(int b=l-1; b>=0; --b) write_bit(out, (c >> b) & 1, &bitBuf, &bitCnt);
            }
            readTotal += n;
            
            if(isLargeFile && (processed + readTotal) % PROGRESS_UPDATE_INTERVAL == 0) {
                print_progress(processed + readTotal, totalSize, "正在写入数据:");
            }
        }
        flush_bit(out, &bitBuf, &bitCnt); // 处理末尾不足 8 位的情况
        
        // --- 6. 完善块信息与报告导出 ---
        long long blockEndPos = _ftelli64(out);
        long long compressedSize = blockEndPos - headerStartPos; // 计算块压缩后的真实物理大小

        // 回填：将精确的压缩大小写入块头，供解压端绝对寻址使用，防止指针漂移
        _fseeki64(out, sizePos, SEEK_SET);
        fwrite(&compressedSize, 8, 1, out);
        _fseeki64(out, blockEndPos, SEEK_SET);

        // 导出该块的详细统计报表到外部文本文件
        double current_time = (double)(clock() - start) / CLOCKS_PER_SEC;
        if(root && g_export_details) {
            export_statistics_to_file(inputPath, blockIdx + 1, freq, lens, codes, currentBlockSize, compressedSize, current_time);
        }

        // 释放资源，准备处理下一块
        free_tree(root);
        processed += currentBlockSize;
        remain -= currentBlockSize;
        blockIdx++;
    }
    
    // --- 7. 完成任务与最终报告 ---
    if (isLargeFile) {
        print_progress(totalSize, totalSize, "压缩完成:    ");
        printf("\n");
    }
    
    free(buffer); 
    fclose(in); 
    fclose(out);

    double time_sec = (double)(clock() - start) / CLOCKS_PER_SEC;
    print_advanced_stats(inputPath, outputPath, time_sec); // 控制台输出性能分析报告面板
}

/**
 * @brief 分块解压主函数
 * 包含密码校验、指针修正和数据还原
 */
void decompressFile_Chunked(const char* inputPath, const char* outputPath) {
    FILE *in = fopen(inputPath, "rb");
    if(!in) { printf("错误：无法打开输入文件 %s\n", inputPath); return; }
    
    // 1. 校验文件魔数
    char magic[4] = {0};
    fread(magic, 1, 3, in);
    if(strcmp(magic, MAGIC_NUMBER) != 0) { printf("格式错误，不是有效的HUF文件！\n"); fclose(in); return; }

    long long totalOriginSize;
    fread(&totalOriginSize, 8, 1, in);

    // 2. 校验密码特征码 (Security Verify)
    reset_key_index();
    const char* expectedStr = KEY_CHECK_PAYLOAD;
    size_t checkLen = strlen(expectedStr);
    int password_ok = 1;

    for (size_t i = 0; i < checkLen; i++) {
        unsigned char b;
        if (fread(&b, 1, 1, in) < 1) { 
            printf("文件头损坏（密码块缺失）！\n"); 
            fclose(in); return; 
        }
        if (xor_with_multi_key(b) != (unsigned char)expectedStr[i]) {
            password_ok = 0;
            break;
        }
    }

    if (!password_ok) {
        printf("\n\n#############################################\n");
        printf("  [错误] 密码错误！解压终止。\n");
        printf("  提示：请检查密钥是否正确，或注意大小写。\n");
        printf("#############################################\n\n");
        fclose(in);
        g_stats.total_files++; 
        return; 
    }
    reset_key_index();

    // 3. 准备输出
    char outDir[CUSTOM_MAX_PATH];
    strcpy(outDir, outputPath);
    char* p = strrchr(outDir, '\\');
    if(p) { *p = '\0'; create_directory_recursive(outDir); }

    FILE *out = fopen(outputPath, "wb");
    if(!out) { printf("错误：无法创建输出文件 %s\n", outputPath); fclose(in); return; }

    unsigned char* buffer = (unsigned char*)malloc(READ_BUFFER_SIZE);
    long long totalDecoded = 0;
    int blockIdx = 0;
    clock_t start = clock();
    int isLargeFile = (totalOriginSize > 1024 * 1024);

    // 4. 循环解压每个块
    while(totalDecoded < totalOriginSize) {
        char blkMagic[4] = {0};
        size_t r = fread(blkMagic, 1, 3, in);
        if(r < 3) break; 

        if(strcmp(blkMagic, BLOCK_MAGIC) != 0) { 
            printf("错误：块 %d 标识符损坏\n", blockIdx + 1); break; 
        }

        long long blockSizeUncompressed, blockSizeCompressed;
        fread(&blockSizeUncompressed, 8, 1, in);
        fread(&blockSizeCompressed, 8, 1, in);

        // 记录块数据起始位置，用于后续指针修正
        long long blockDataStart = _ftelli64(in);
        long long nextBlockPos = blockDataStart + blockSizeCompressed;

        // 重建规范哈夫曼树
        Node* root = rebuildCanonicalTree(in); 
        
        // 计算纯压缩数据体大小
        long long bytesInBlock = 0;
        long long headerSize = _ftelli64(in) - blockDataStart;
        long long dataBodySize = blockSizeCompressed - headerSize;

        if(dataBodySize < 0) { 
            _fseeki64(in, nextBlockPos, SEEK_SET); 
            continue; 
        }

        Node* curr = root;
        reset_key_index();
        long long compressedRead = 0;
        
        // 解压数据流
        while(bytesInBlock < blockSizeUncompressed && compressedRead < dataBodySize) {
            long long toRead = dataBodySize - compressedRead;
            if(toRead > READ_BUFFER_SIZE) toRead = READ_BUFFER_SIZE;
            
            size_t n = fread(buffer, 1, (size_t)toRead, in);
            compressedRead += n;

            for(size_t i=0; i<n; ++i) {
                unsigned char b = xor_with_multi_key(buffer[i]);
                for(int bit=7; bit>=0; --bit) {
                    if(bytesInBlock >= blockSizeUncompressed) break;
                    int val = (b >> bit) & 1;
                    if(root) {
                        if(val == 0) curr = curr->left; else curr = curr->right;
                        if(!curr->left && !curr->right) { // 叶子节点
                            fputc(curr->ch, out);
                            bytesInBlock++;
                            curr = root;
                        }
                    }
                }
            }
            if(isLargeFile && (totalDecoded + bytesInBlock) % PROGRESS_UPDATE_INTERVAL == 0) {
                print_progress(totalDecoded + bytesInBlock, totalOriginSize, "正在解压数据:");
            }
        }
        
        totalDecoded += bytesInBlock;
        blockIdx++;
        
        // 关键：强制指针跳转，修正 fread 缓冲区造成的偏移
        _fseeki64(in, nextBlockPos, SEEK_SET);
        free_tree(root);
    }
    
    // 5. 打印解压结果
    if (isLargeFile) {
        print_progress(totalDecoded, totalOriginSize, "解压完成:    ");
        printf("\n");
    } else {
        printf("  [完成] 解压校验: %s\n", (totalDecoded == totalOriginSize) ? "通过" : "失败");
    }

    free(buffer); fclose(in); fclose(out);
    double time_sec = (double)(clock() - start) / CLOCKS_PER_SEC;
    
    g_stats.total_files++;
    if (totalDecoded == totalOriginSize) g_stats.success_files++;
    g_stats.total_time += time_sec;
    
    // 仅大文件显示解压性能面板
    if (!isLargeFile) {
         printf(" | 耗时: %.3fs\n", time_sec);
    } else {
         printf("============== 解压统计 ==============\n");
         printf("  耗时:           %.3f 秒\n", time_sec);
         printf("  平均速度:       %.2f MB/s\n", (totalOriginSize > 0 && time_sec > 0) ? (totalOriginSize/1024.0/1024.0)/time_sec : 0.0);
         printf("======================================\n");
    }
}

// =================================================================================
// 目录遍历与递归辅助 (Directory Traversing)
// =================================================================================

int is_file(const char* path) {
    DWORD a = GetFileAttributesA(path);
    return (a != INVALID_FILE_ATTRIBUTES) && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
int is_directory(const char* path) {
    DWORD a = GetFileAttributesA(path);
    return (a != INVALID_FILE_ATTRIBUTES) && (a & FILE_ATTRIBUTE_DIRECTORY);
}
int create_directory_recursive(const char* path) {
    char tmp[CUSTOM_MAX_PATH]; strcpy(tmp, path);
    for(char* p = tmp+1; *p; p++) {
        if(*p == '\\' || *p == '/') {
            char c = *p; *p = 0;
            if(tmp[1] != ':') CreateDirectoryA(tmp, NULL);
            *p = c;
        }
    }
    return CreateDirectoryA(tmp, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}

void process_directory_internal(const char* src, const char* dst, int mode) {
    char query[CUSTOM_MAX_PATH]; sprintf(query, "%s\\*.*", src);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(query, &fd);
    if(h == INVALID_HANDLE_VALUE) return;
    do {
        if(strcmp(fd.cFileName, ".")==0 || strcmp(fd.cFileName, "..")==0) continue;
        char sPath[CUSTOM_MAX_PATH], dPath[CUSTOM_MAX_PATH];
        sprintf(sPath, "%s\\%s", src, fd.cFileName);
        sprintf(dPath, "%s\\%s", dst, fd.cFileName);
        if(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            create_directory_recursive(dPath);
            process_directory_internal(sPath, dPath, mode);
        } else {
            if(mode == 1) { 
                strcat(dPath, ".huf");
                printf("\n正在处理: %-30s\n", fd.cFileName);
                compressFile_Chunked(sPath, dPath);
            } else { 
                char* ext = strrchr(fd.cFileName, '.');
                if(ext && strcmp(ext, ".huf")==0) {
                    *strrchr(dPath, '.') = 0; 
                    printf("\n正在处理: %-30s\n", fd.cFileName);
                    decompressFile_Chunked(sPath, dPath);
                }
            }
        }
    } while(FindNextFileA(h, &fd));
    FindClose(h);
}

void process_directory(const char* src, const char* dst, int mode) {
    if(!is_directory(src)) { printf("错误：源路径 '%s' 不是文件夹\n", src); return; }
    create_directory_recursive(dst);
    
    reset_batch_stats(); 
    printf("\n=== 开始批量任务 ===\n");
    process_directory_internal(src, dst, mode);
    print_batch_summary(); 
}