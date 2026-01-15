#include "common.h"
#include "file_ops.h"

int g_print_coding_table = 0; // 定义变量
int g_export_details = 0;

int main() {
    // 设置控制台代码页为 UTF-8 防止中文乱码 (Windows)
    SetConsoleOutputCP(65001); 

    printf("======================================\n");
    printf("   哈夫曼压缩工具 (分块 + 规范编码版)\n");
    printf("======================================\n");
    
    printf("请输入加密/解密密钥 (回车跳过): ");
    fgets(encryption_key, MAX_KEY_LEN, stdin);
    encryption_key[strcspn(encryption_key, "\r\n")] = 0;
    key_length = strlen(encryption_key);

    printf("是否打印每个块的哈夫曼编码表? (1=是, 0=否): ");
    int print_choice;
    scanf("%d", &print_choice);
    g_print_coding_table = (print_choice == 1);

    printf("是否将完整编码表和统计图导出到文本文件? (1=是, 0=否): ");
    int export_choice;
    scanf("%d", &export_choice);
    g_export_details = (export_choice == 1);
    getchar(); // 清除换行符

    int mode;
    char src[CUSTOM_MAX_PATH], dst[CUSTOM_MAX_PATH];
    
    printf("\n功能菜单:\n");
    printf("1. 压缩单个文件\n");
    printf("2. 解压单个文件\n");
    printf("3. 批量压缩文件夹\n");
    printf("4. 批量解压文件夹\n");
    printf("请选择 (1-4): ");
    
    if(scanf("%d", &mode) != 1) return 1; 
    getchar(); 

    printf("源路径: "); 
    fgets(src, CUSTOM_MAX_PATH, stdin); 
    src[strcspn(src, "\r\n")] = 0;
    
    printf("目标路径: "); 
    fgets(dst, CUSTOM_MAX_PATH, stdin); 
    dst[strcspn(dst, "\r\n")] = 0;

    switch(mode) {
        case 1: compressFile_Chunked(src, dst); break;
        case 2: decompressFile_Chunked(src, dst); break;
        case 3: process_directory(src, dst, 1); break;
        case 4: process_directory(src, dst, 2); break;
        default: printf("无效的选择。\n");
    }

    printf("\n按任意键退出...");
    getchar();
    return 0;
}