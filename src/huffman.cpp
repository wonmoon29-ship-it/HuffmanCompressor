#include "huffman.h"
#include <stdlib.h>

/**
 * @struct MinHeap
 * @brief 最小堆结构体，用于贪心算法中的优先队列
 */
typedef struct {
    int size;       // 当前堆中元素数量
    Node **array;   // 指针数组，存储哈夫曼树节点指针
} MinHeap;

/* ==================================================================
 * 基础堆操作函数 (MinHeap Operations)
 * ================================================================== */

/**
 * @brief 创建一个新的哈夫曼树节点
 * @param ch 字符值（仅叶子节点有效）
 * @param freq 频率权重
 * @return 新分配的节点指针
 */
Node* newNode(unsigned char ch, long long freq) {
    Node* temp = (Node*)malloc(sizeof(Node));
    temp->left = temp->right = NULL;
    temp->ch = ch; 
    temp->freq = freq;
    return temp;
}

// 交换两个节点指针
void swapNode(Node** a, Node** b) { Node* t = *a; *a = *b; *b = t; }

/**
 * @brief 最小堆化 (Min-Heapify)
 * 维护堆性质：父节点频率 <= 子节点频率
 * @param idx 当前调整的节点索引
 */
void minHeapify(MinHeap* minHeap, int idx) {
    int smallest = idx;
    int left = 2 * idx + 1, right = 2 * idx + 2;
    if (left < minHeap->size && minHeap->array[left]->freq < minHeap->array[smallest]->freq) smallest = left;
    if (right < minHeap->size && minHeap->array[right]->freq < minHeap->array[smallest]->freq) smallest = right;
    if (smallest != idx) { swapNode(&minHeap->array[smallest], &minHeap->array[idx]); minHeapify(minHeap, smallest); }
}

/**
 * @brief 提取堆顶元素（最小值）
 * @return 频率最小的节点指针
 */
Node* extractMin(MinHeap* minHeap) {
    Node* temp = minHeap->array[0];
    minHeap->array[0] = minHeap->array[minHeap->size - 1];
    --minHeap->size; minHeapify(minHeap, 0);
    return temp;
}

/**
 * @brief 插入新节点到堆中
 * 自底向上调整位置，保持最小堆性质
 */
void insertMinHeap(MinHeap* minHeap, Node* node) {
    ++minHeap->size;
    int i = minHeap->size - 1;
    while (i && node->freq < minHeap->array[(i - 1) / 2]->freq) {
        minHeap->array[i] = minHeap->array[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    minHeap->array[i] = node;
}

// 递归释放哈夫曼树内存
void free_tree(Node* root) {
    if(!root) return;
    free_tree(root->left); free_tree(root->right); free(root);
}

/* ==================================================================
 * 核心算法实现 (Core Algorithms)
 * ================================================================== */

/**
 * @brief 构建哈夫曼树 (Huffman Tree Construction)
 * 采用贪心策略，通过最小堆不断合并频率最小的两个节点
 * @param freq 字符频率数组
 * @return 哈夫曼树根节点指针
 */
Node* buildHuffmanTree(long long freq[]) {
    // 1. 初始化最小堆
    MinHeap* minHeap = (MinHeap*)malloc(sizeof(MinHeap));
    minHeap->size = 0;
    minHeap->array = (Node**)malloc(MAX_SYMBOLS * sizeof(Node*));
    int valid = 0;

    // 2. 将所有有效频率的字符作为叶子节点入堆
    for(int i=0; i<MAX_SYMBOLS; ++i) {
        if(freq[i] > 0) {
            insertMinHeap(minHeap, newNode((unsigned char)i, freq[i]));
            valid++;
        }
    }

    if(valid == 0) { free(minHeap->array); free(minHeap); return NULL; }
    
    // 特殊情况：只有一种字符
    if(valid == 1) { 
        Node* single = extractMin(minHeap);
        Node* root = newNode(0, single->freq);
        root->left = single; // 强制变为左孩子，确保高度至少为1
        free(minHeap->array); free(minHeap);
        return root;
    }

    // 3. 循环合并：直到堆中只剩一个根节点
    while(minHeap->size > 1) {
        Node *l = extractMin(minHeap); // 取最小
        Node *r = extractMin(minHeap); // 取次小
        
        // 创建父节点，频率为左右子节点之和
        Node *top = newNode(0, l->freq + r->freq);
        top->left = l; 
        top->right = r;
        
        insertMinHeap(minHeap, top);   // 父节点放回堆中
    }

    // 4. 返回根节点
    Node* res = extractMin(minHeap);
    free(minHeap->array); free(minHeap);
    return res;
}

/**
 * @brief 递归获取所有字符的编码长度
 * @param root 当前节点
 * @param len 当前深度（即码长）
 * @param lens 输出数组：存储每个字符对应的码长
 */
void getCodeLens(Node* root, int len, int lens[]) {
    if(!root) return;
    if(!root->left && !root->right) { // 到达叶子节点
        lens[root->ch] = len;
        return;
    }
    getCodeLens(root->left, len+1, lens);
    getCodeLens(root->right, len+1, lens);
}

/**
 * @brief 生成规范哈夫曼编码 (Canonical Huffman Code)
 * 根据码长表生成唯一的编码，无需存储树结构
 * @param lens 输入：每个字符的码长
 * @param cache 输出：生成的编码缓存表
 */
void generateCanonicalCodes(int lens[], HuffmanCodeCache cache[]) {
    int maxLen = 0;
    for(int i=0; i<MAX_SYMBOLS; ++i) if(lens[i] > maxLen) maxLen = lens[i];

    // 1. 统计每个码长有多少个字符 (Length Count)
    int* lenCount = (int*)calloc(maxLen + 1, sizeof(int));
    for(int i=0; i<MAX_SYMBOLS; ++i) if(lens[i] > 0) lenCount[lens[i]]++;

    // 2. 计算每个码长的起始编码值 (Next Code)
    // 算法核心：Code = (PreCode + Count) << 1
    unsigned int* nextCode = (unsigned int*)malloc((maxLen + 1) * sizeof(unsigned int));
    unsigned int code = 0;
    lenCount[0] = 0;
    for(int bits=1; bits<=maxLen; ++bits) {
        code = (code + lenCount[bits-1]) << 1;
        nextCode[bits] = code;
    }

    // 3. 分配编码：同码长的字符按ASCII顺序递增分配
    for(int i=0; i<MAX_SYMBOLS; ++i) {
        if(lens[i] > 0) {
            cache[i].len = lens[i];
            cache[i].code = nextCode[lens[i]]++; // 分配并自增
        }
    }
    free(lenCount); free(nextCode);
}

/**
 * @brief 重建哈夫曼树 (用于解压)
 * 根据文件头中的规范编码表重建树结构
 * @param in 输入文件流
 * @return 重建后的哈夫曼树根节点
 */
Node* rebuildCanonicalTree(FILE* in) {
    // 1. 读取有效字符总数 (2字节，防止256溢出)
    unsigned char countBytes[2];
    if(fread(countBytes, 1, 2, in) < 2) return NULL;
    
    int count = (countBytes[0] << 8) | countBytes[1]; 
    if(count == 0) return NULL;

    // 2. 读取 (字符, 码长) 对
    CanonicalEntry* entries = (CanonicalEntry*)malloc(count * sizeof(CanonicalEntry));
    for(int i=0; i<count; ++i) {
        fread(&entries[i].sym, 1, 1, in);
        fread(&entries[i].len, 1, 1, in);
    }

    // 3. 重新计算基准编码 (逻辑同压缩端)
    int maxLen = 0;
    for(int i=0; i<count; ++i) if(entries[i].len > maxLen) maxLen = entries[i].len;
    
    int* lenCount = (int*)calloc(maxLen + 1, sizeof(int));
    for(int i=0; i<count; ++i) lenCount[entries[i].len]++;

    unsigned int* nextCode = (unsigned int*)malloc((maxLen + 1) * sizeof(unsigned int));
    unsigned int code = 0;
    lenCount[0] = 0;
    for(int bits=1; bits<=maxLen; ++bits) {
        code = (code + lenCount[bits-1]) << 1;
        nextCode[bits] = code;
    }

    // 4. 根据编码插入节点重建树
    Node* root = newNode(0, 0); 
    for(int i=0; i<count; ++i) {
        int len = entries[i].len;
        unsigned int c = nextCode[len]++;
        unsigned char sym = entries[i].sym;

        Node* curr = root;
        // 按位路径插入树中
        for(int bit=len-1; bit>=0; --bit) {
            int b = (c >> bit) & 1;
            if(b == 0) {
                if(!curr->left) curr->left = newNode(0, 0);
                curr = curr->left;
            } else {
                if(!curr->right) curr->right = newNode(0, 0);
                curr = curr->right;
            }
        }
        curr->ch = sym; // 叶子节点记录字符
    }

    free(entries); free(lenCount); free(nextCode);
    return root;
}

// 递归打印树结构 (可视化)
void print_tree_visual(Node* root, char* prefix, int isLeft, int level) {
    if (root == NULL || level > 4) return; // 限制深度为4层，防止大文件树太深刷屏

    printf("%s", prefix);
    printf("%s", (isLeft ? "├── " : "└── "));

    if (!root->left && !root->right) {
        // 叶子节点
        unsigned char c = root->ch;
        char view = (c >= 32 && c <= 126) ? (char)c : '.';
        printf("[%02X %c] (%lld)\n", c, view, root->freq);
    } else {
        // 内部节点
        printf("sum:%lld\n", root->freq);
    }

    char newPrefix[256];
    sprintf(newPrefix, "%s%s", prefix, (isLeft ? "│   " : "    "));

    print_tree_visual(root->left, newPrefix, 1, level + 1);
    print_tree_visual(root->right, newPrefix, 0, level + 1);
}