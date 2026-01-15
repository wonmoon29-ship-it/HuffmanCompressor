# 📦 Huffman Compressor (Chunked & Secure)

![Language](https://img.shields.io/badge/language-C%2B%2B-blue.svg)
![Platform](https://img.shields.io/badge/platform-Windows-lightgrey.svg)
![License](https://img.shields.io/badge/license-MIT-green.svg)

一个高性能、支持分块处理和加密保护的文件压缩工具。基于 **规范哈夫曼编码 (Canonical Huffman Coding)** 实现，专为处理大文件和批量任务设计。

## ✨ 主要特性 (Key Features)

* **⚡ 分块压缩 (Chunked Processing)**
    * 采用 **64MB** 分块策略，支持处理 GB 级超大文件，有效控制内存占用。
    * 双遍扫描 (Two-Pass) 算法：先统计频率建树，再执行位流写入。

* **🔒 安全加密 (Security)**
    * 内置 **循环异或加密 (Cyclic XOR Encryption)**。
    * 具备密码特征码校验机制 (`KEY_CHECK_PAYLOAD`)，解压时自动验证密码正确性，防止生成错误文件。

* **📊 详细统计 (Detailed Statistics)**
    * 提供可视化的 **字符频率直方图** 和 **哈夫曼树结构** 预览。
    * 支持导出详细的分析报告（包含压缩率、ASCII对比、完整编码表）到 `huffman_reports/` 目录。

* **💾 空间优化 (Space Optimization)**
    * 使用 **规范哈夫曼编码**：仅存储 (字符, 码长) 对，无需存储完整的树结构，显著减小文件头体积。

* **📂 批量处理 (Batch Operations)**
    * 支持递归遍历文件夹，自动保持目录结构进行批量压缩或解压。

## 🛠️ 构建方法 (Build)

本项目依赖 Windows API (`windows.h`)，建议在 Windows 环境下使用 MSVC 或 MinGW 编译。推荐使用 CMake 构建系统。

### 前置要求
* C++ 编译器 (支持 C++11 或更高)
* CMake (3.10+)

### 编译步骤

1.  **克隆仓库**
    ```bash
    git clone [https://github.com/YourUsername/HuffmanCompressor.git](https://github.com/YourUsername/HuffmanCompressor.git)
    cd HuffmanCompressor
    ```

2.  **生成工程文件**
    ```bash
    mkdir build
    cd build
    cmake ..
    ```

3.  **编译**
    ```bash
    cmake --build .
    ```

编译成功后，将在 `build/` 目录下生成可执行文件 (如 `huffman.exe`)。

## 🚀 使用说明 (Usage)

运行程序后，请按照控制台提示操作：

### 1. 启动设置
* **输入密钥**：输入用于加密/解密的字符串（直接回车则不加密）。
* **打印编码表**：选择是否在控制台预览当前块的哈夫曼编码 (Top 50)。
* **导出报告**：选择是否将详细统计信息保存到 `.txt` 文件中。

### 2. 功能菜单
程序提供以下四种模式：

1.  **压缩单个文件** (`.huf` 格式)
2.  **解压单个文件**
3.  **批量压缩文件夹** (递归处理)
4.  **批量解压文件夹** (保持目录结构)

### 3. 文件格式说明
生成的文件包含以下结构：
* **Global Header**: `HUF` 魔数 + 原始文件大小 + 加密校验块。
* **Data Blocks**: `BLK` 标识 + 块头 (规范编码表) + 压缩数据流。

## 📂 项目结构

```text
HuffmanCompressor/
├── src/
│   ├── main.cpp        # 程序入口与菜单交互
│   ├── file_ops.cpp    # 文件I/O、加密逻辑与统计导出
│   └── huffman.cpp     # 哈夫曼树构建、编码生成算法
├── include/
│   ├── common.h        # 全局配置宏、结构体定义
│   ├── file_ops.h      # 业务逻辑接口声明
│   └── huffman.h       # 核心算法接口声明
├── huffman_reports/    # (运行时生成) 存放统计报告
└── CMakeLists.txt      # 构建脚本
```
## 📝 技术细节
* **Magic Number**: `HUF`

* **Default Chunk Size**: 64 MB

* **Read Buffer**: 4 MB

* **Max Symbols**: 256 (Byte-level processing)

## 📄 License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.