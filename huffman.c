#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TREE_NODES 511
#define BUFFER_SIZE 1024
// 存储单个文件信息的结构体
typedef struct {
    char filename[256]; // 文件名（最多255个字符）
    long size;           // 文件原始大小
} FileInfo;

// 霍夫曼树节点结构体
typedef struct HuffmanNode {
    unsigned char data;       // 字符数据
    unsigned int freq;        // 出现频率
    struct HuffmanNode *left, *right, *parent;
} HuffmanNode;

// 霍夫曼编码表结构体
typedef struct {
    unsigned char code[256];  // 存储编码
    int len;                  // 编码长度
} HuffmanCode;

HuffmanNode* heap[MAX_TREE_NODES];
int heapSize = 0;
HuffmanCode codes[256];
unsigned char freqTable[256] = {0};

// 交换两个节点（用于优先队列）
void swap(HuffmanNode** a, HuffmanNode** b) {
    HuffmanNode* t = *a;
    *a = *b;
    *b = t;
}

// 堆调整（小顶堆）
void heapify(int idx) {
    int smallest = idx;
    int left = 2 * idx + 1;
    int right = 2 * idx + 2;

    if (left < heapSize && heap[left]->freq < heap[smallest]->freq)
        smallest = left;
    if (right < heapSize && heap[right]->freq < heap[smallest]->freq)
        smallest = right;
    if (smallest != idx) {
        swap(&heap[idx], &heap[smallest]);
        heapify(smallest);
    }
}

// 构建小顶堆
void buildHeap() {
    for (int i = (heapSize - 2) / 2; i >= 0; i--)
        heapify(i);
}

// 弹出堆顶（最小频率节点）
HuffmanNode* extractMin() {
    HuffmanNode* min = heap[0];
    heap[0] = heap[--heapSize];
    heapify(0);
    return min;
}

// 插入节点到堆中
void insertHeap(HuffmanNode* node) {
    heap[heapSize] = node;
    int i = heapSize++;
    while (i > 0 && heap[(i - 1) / 2]->freq > heap[i]->freq) {
        swap(&heap[i], &heap[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
}

// 创建新节点
HuffmanNode* createNode(unsigned char data, unsigned int freq) {
    HuffmanNode* node = (HuffmanNode*)malloc(sizeof(HuffmanNode));
    node->data = data;
    node->freq = freq;
    node->left = node->right = node->parent = NULL;
    return node;
}

// 统计文件中字符频率
void countFrequency(const char* filename) {
    FILE* fp = fopen(filename, "rb");
    if (!fp) {
        printf("错误：无法打开文件 %s\n", filename);
        exit(1);
    }
    memset(freqTable, 0, sizeof(freqTable));
    unsigned char buffer[BUFFER_SIZE];
    size_t bytesRead;
    while ((bytesRead = fread(buffer, 1, BUFFER_SIZE, fp)) > 0) {
        for (size_t i = 0; i < bytesRead; i++)
            freqTable[buffer[i]]++;
    }
    fclose(fp);
}

// 构建霍夫曼树
HuffmanNode* buildHuffmanTree() {
    heapSize = 0;
    // 初始化叶子节点
    for (int i = 0; i < 256; i++) {
        if (freqTable[i] > 0) {
            HuffmanNode* node = createNode((unsigned char)i, freqTable[i]);
            insertHeap(node);
        }
    }
    // 特殊情况：只有一种字符
    if (heapSize == 1) {
        HuffmanNode* node = createNode(0, 1);
        node->left = extractMin();
        node->left->parent = node;
        return node;
    }
    // 合并节点构建树
    while (heapSize > 1) {
        HuffmanNode* left = extractMin();
        HuffmanNode* right = extractMin();
        HuffmanNode* parent = createNode(0, left->freq + right->freq);
        parent->left = left;
        parent->right = right;
        left->parent = parent;
        right->parent = parent;
        insertHeap(parent);
    }
    return extractMin();
}

// 生成霍夫曼编码表
void generateCodes(HuffmanNode* root, unsigned char* code, int len) {
    if (root == NULL) return;
    if (root->left == NULL && root->right == NULL) {
        codes[root->data].len = len;
        memcpy(codes[root->data].code, code, len);
        return;
    }
    // 左子树编码0
    code[len] = 0;
    generateCodes(root->left, code, len + 1);
    // 右子树编码1
    code[len] = 1;
    generateCodes(root->right, code, len + 1);
}

// 压缩文件
void compressFile(const char* inputFile, const char* outputFile) {
    countFrequency(inputFile);
    HuffmanNode* root = buildHuffmanTree();
    unsigned char code[256];
    generateCodes(root, code, 0);

    FILE* in = fopen(inputFile, "rb");
    FILE* out = fopen(outputFile, "wb");
    if (!in || !out) {
        printf("错误：文件打开失败\n");
        exit(1);
    }

    // 写入频率表（解压时需要）
    fwrite(freqTable, sizeof(freqTable), 1, out);

    unsigned char buffer[BUFFER_SIZE];
    unsigned char outBuffer = 0;
    int bitCount = 0;
    size_t bytesRead;

    while ((bytesRead = fread(buffer, 1, BUFFER_SIZE, in)) > 0) {
        for (size_t i = 0; i < bytesRead; i++) {
            HuffmanCode* c = &codes[buffer[i]];
            for (int j = 0; j < c->len; j++) {
                outBuffer <<= 1;
                outBuffer |= c->code[j];
                bitCount++;
                if (bitCount == 8) {
                    fputc(outBuffer, out);
                    outBuffer = 0;
                    bitCount = 0;
                }
            }
        }
    }
    // 写入剩余不足8位的部分
    if (bitCount > 0) {
        outBuffer <<= (8 - bitCount);
        fputc(outBuffer, out);
    }

    fclose(in);
    fclose(out);
    printf("压缩完成！输出文件：%s\n", outputFile);
}
// 多文件压缩函数
void compressMultiFiles(int fileCount, char** files, const char* outputFile) {
    FILE* out = fopen(outputFile, "wb");
    if (!out) { 
        printf("错误：无法创建压缩文件 %s\n", outputFile); 
        exit(1); 
    }

    // 1. 写入文件头：文件个数
    fwrite(&fileCount, sizeof(int), 1, out);

    // 2. 统计所有文件的字符频率（共用一个霍夫曼树）
    memset(freqTable, 0, sizeof(freqTable));
    for (int i = 0; i < fileCount; i++) {
        FILE* fp = fopen(files[i], "rb");
        if (!fp) { 
            printf("警告：无法打开文件 %s，跳过\n", files[i]); 
            continue; 
        }
        unsigned char buf[BUFFER_SIZE]; 
        size_t bytesRead;
        while ((bytesRead = fread(buf, 1, BUFFER_SIZE, fp)) > 0) {
            for (size_t j = 0; j < bytesRead; j++)
                freqTable[buf[j]]++;
        }
        fclose(fp);
    }

    // 3. 构建霍夫曼树和编码表（复用原代码逻辑）
    HuffmanNode* root = buildHuffmanTree();
    unsigned char code[256];
    generateCodes(root, code, 0);

    // 4. 写入频率表（解压时需要）
    fwrite(freqTable, sizeof(freqTable), 1, out);

    // 5. 遍历每个文件，写入元数据+压缩数据
    for (int i = 0; i < fileCount; i++) {
        FILE* in = fopen(files[i], "rb");
        if (!in) continue;

        // 写入当前文件的元数据（文件名+大小）
        FileInfo info;
        strncpy(info.filename, files[i], sizeof(info.filename)-1);
        info.filename[sizeof(info.filename)-1] = '\0'; // 防止字符串溢出
        fseek(in, 0, SEEK_END);
        info.size = ftell(in);
        rewind(in);
        fwrite(&info, sizeof(FileInfo), 1, out);

        // 写入压缩数据（和原compressFile逻辑一致）
        unsigned char buffer[BUFFER_SIZE];
        unsigned char outBuffer = 0;
        int bitCount = 0;
        size_t bytesRead;

        while ((bytesRead = fread(buffer, 1, BUFFER_SIZE, in)) > 0) {
            for (size_t j = 0; j < bytesRead; j++) {
                HuffmanCode* c = &codes[buffer[j]];
                for (int k = 0; k < c->len; k++) {
                    outBuffer <<= 1;
                    outBuffer |= c->code[k];
                    bitCount++;
                    if (bitCount == 8) {
                        fputc(outBuffer, out);
                        outBuffer = 0;
                        bitCount = 0;
                    }
                }
            }
        }
        // 写入剩余不足8位的部分
        if (bitCount > 0) {
            outBuffer <<= (8 - bitCount);
            fputc(outBuffer, out);
        }
        fclose(in);
        printf("已压缩文件：%s\n", files[i]);
    }

    fclose(out);
    printf("多文件压缩完成！输出文件：%s\n", outputFile);
}

// 解压文件
void decompressFile(const char* inputFile, const char* outputFile) {
    FILE* in = fopen(inputFile, "rb");
    FILE* out = fopen(outputFile, "wb");
    if (!in || !out) {
        printf("错误：文件打开失败\n");
        exit(1);
    }

    // 读取频率表
    fread(freqTable, sizeof(freqTable), 1, in);
    HuffmanNode* root = buildHuffmanTree();
    HuffmanNode* current = root;

    int bit;
    unsigned char byte;
    while (fread(&byte, 1, 1, in) > 0) {
        for (int i = 7; i >= 0; i--) {
            bit = (byte >> i) & 1;
            if (bit == 0)
                current = current->left;
            else
                current = current->right;
            // 到达叶子节点，写入数据
            if (current->left == NULL && current->right == NULL) {
                fputc(current->data, out);
                current = root;
            }
        }
    }

    fclose(in);
    fclose(out);
    printf("解压完成！输出文件：%s\n", outputFile);
}
// 多文件解压函数
void decompressMultiFiles(const char* inputFile) {
    FILE* in = fopen(inputFile, "rb");
    if (!in) { 
        printf("错误：无法打开压缩文件 %s\n", inputFile); 
        exit(1); 
    }

    // 1. 读取文件头：文件个数
    int fileCount;
    fread(&fileCount, sizeof(int), 1, in);

    // 2. 读取频率表，重建霍夫曼树
    fread(freqTable, sizeof(freqTable), 1, in);
    HuffmanNode* root = buildHuffmanTree();

    // 3. 逐个解压文件
    for (int i = 0; i < fileCount; i++) {
        FileInfo info;
        fread(&info, sizeof(FileInfo), 1, in);
        FILE* out = fopen(info.filename, "wb");
        if (!out) { 
            printf("错误：无法创建文件 %s\n", info.filename); 
            continue; 
        }

        // 读取压缩数据并解压（和原decompressFile逻辑一致）
        HuffmanNode* current = root;
        unsigned char byte;
        long bytesWritten = 0;
        while (bytesWritten < info.size && fread(&byte, 1, 1, in) > 0) {
            for (int j = 7; j >= 0; j--) {
                int bit = (byte >> j) & 1;
                if (bit == 0)
                    current = current->left;
                else
                    current = current->right;
                // 到达叶子节点，写入数据
                if (current->left == NULL && current->right == NULL) {
                    fputc(current->data, out);
                    bytesWritten++;
                    current = root;
                    if (bytesWritten == info.size) break;
                }
            }
        }
        fclose(out);
        printf("已还原文件：%s\n", info.filename);
    }

    fclose(in);
    printf("多文件解压完成！\n");
}

// 释放霍夫曼树内存
void freeHuffmanTree(HuffmanNode* root) {
    if (root == NULL) return;
    freeHuffmanTree(root->left);
    freeHuffmanTree(root->right);
    free(root);
}

int main(int argc, char* argv[]) {
    // 处理单文件/多文件压缩（参数数量≥4）
    if (argc >= 4) {
        if (strcmp(argv[1], "-c") == 0) {
            compressFile(argv[2], argv[3]);
        } else if (strcmp(argv[1], "-mc") == 0) {
            compressMultiFiles(argc-3, &argv[2], argv[argc-1]);
        } else if (strcmp(argv[1], "-d") == 0) {
            decompressFile(argv[2], argv[3]);
        }
    }
    // 处理多文件解压（参数数量=3）
    else if (argc == 3) {
        if (strcmp(argv[1], "-md") == 0) {
            decompressMultiFiles(argv[2]);
        } else {
            printf("===== 霍夫曼压缩工具 使用说明 =====\n");
            printf("单文件压缩：%s -c 输入文件 压缩文件\n", argv[0]);
            printf("单文件解压：%s -d 压缩文件 输出文件\n", argv[0]);
            printf("多文件压缩：%s -mc 文件1 文件2 ... 压缩文件\n", argv[0]);
            printf("多文件解压：%s -md 压缩文件\n", argv[0]);
            printf("====================================\n");
        }
    }
    // 参数不足，打印帮助说明
    else {
        printf("===== 霍夫曼压缩工具 使用说明 =====\n");
        printf("单文件压缩：%s -c 输入文件 压缩文件\n", argv[0]);
        printf("单文件解压：%s -d 压缩文件 输出文件\n", argv[0]);
        printf("多文件压缩：%s -mc 文件1 文件2 ... 压缩文件\n", argv[0]);
        printf("多文件解压：%s -md 压缩文件\n", argv[0]);
        printf("====================================\n");
    }

    system("pause");
    return 0;
}
