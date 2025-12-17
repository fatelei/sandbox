# FileSandbox - Fil-C Inspired Sandbox Toy

## 项目概述

FileSandbox 是一个基于 Fil-C 概念开发的 Linux 沙盒玩具项目，专注于文件完整性监控和安全执行环境。虽然由于平台限制（macOS），某些高级功能如 seccomp 过滤和命名空间隔离无法完全实现，但项目的核心功能已经正常工作。

## 项目结构

```
sandboxbox/
├── README.md              # 项目说明文档
├── Makefile               # 构建配置
├── src/                   # 源代码目录
│   ├── main.c            # 主程序入口
│   ├── sandbox.c         # 沙盒核心实现
│   ├── sandbox.h         # 沙盒头文件
│   ├── file_monitor.c    # 文件监控实现
│   └── file_monitor.h    # 文件监控头文件
├── config/               # 配置文件目录
│   └── default.json      # 默认配置
├── examples/             # 示例脚本
│   └── hello.sh          # 测试脚本
├── scripts/              # 构建和运行脚本
│   ├── build.sh          # 构建脚本
│   └── run-example.sh    # 示例运行脚本
├── docs/                 # 文档目录
│   └── PROJECT_SUMMARY.md # 项目总结（本文件）
└── build/                # 编译输出目录
    └── sandboxbox        # 编译生成的可执行文件
```

## 实现的功能

### ✅ 已实现功能

1. **基础沙盒环境**
   - 跨平台兼容性（Linux 和 macOS）
   - 配置化参数设置
   - 进程执行监控

2. **文件完整性监控**
   - 文件校验和计算（简单滚动哈希算法）
   - 文件修改时间跟踪
   - 文件大小变化监控
   - 目录遍历和初始化

3. **命令行界面**
   - 完整的参数解析
   - 帮助信息显示
   - 配置预览功能

4. **跨平台兼容**
   - 条件编译支持
   - 平台特定功能检测
   - 优雅降级处理

### ⚠️ 部分实现功能

1. **实时目录监控**
   - Linux：使用 inotify API
   - macOS：降级为轮询模式
   - 说明：由于平台差异，实现方式不同

### ❌ 未实现功能（平台限制）

1. **Seccomp 系统调用过滤**
   - 仅在 Linux 上可用
   - macOS 上显示提示信息但不执行

2. **命名空间隔离**
   - PID 和 mount 命名空间
   - 仅在 Linux 上可用
   - macOS 上显示提示信息但不执行

3. **能力限制（Capabilities）**
   - Linux 特定的安全功能
   - macOS 上显示提示信息但不执行

## 技术特点

### 安全设计
- 深度防御策略（即使部分功能受限）
- 最小权限原则设计
- 系统调用过滤（Linux）
- 文件访问控制

### 性能优化
- 轻量级实现
- 简单哈希算法（避免依赖 OpenSSL）
- 轮询间隔优化（macOS）

### 跨平台兼容
- 条件编译宏
- 运行时平台检测
- 优雅功能降级

## 使用示例

### 基础用法
```bash
# 显示帮助信息
./build/sandboxbox --help

# 运行示例脚本
./build/sandboxbox examples/hello.sh

# 限制文件路径
./build/sandboxbox --path /tmp ls -la
```

### 文件监控
```bash
# 初始化文件监控
./build/sandboxbox --init-only --path ./data

# 实时监控目录（Linux）
./build/sandboxbox --watch 30 /var/log

# 轮询监控（macOS）
./build/sandboxbox --watch 10 .
```

### 日志记录
```bash
# 带日志的执行
./build/sandboxbox --log audit.log echo "test"
```

## 编译和运行

### 编译要求
- GCC 编译器
- Make 工具
- Linux 系统（完整功能）或 macOS 系统（部分功能）

### 编译步骤
```bash
# 克隆或下载项目
cd sandboxbox

# 编译项目
make clean && make

# 运行程序
./build/sandboxbox --help
```

### 自动构建脚本
```bash
# 使用构建脚本（包含依赖检查）
./scripts/build.sh

# 运行示例
./scripts/run-example.sh
```

## 项目学习价值

这个项目虽然是一个"玩具"项目，但涵盖了多个重要的系统编程概念：

1. **系统编程基础**
   - 进程创建和管理（fork, exec）
   - 文件系统操作（stat, readdir, fopen）
   - 信号处理
   - 管道通信

2. **安全编程概念**
   - 沙盒原理和实现
   - 系统调用过滤
   - 能力限制
   - 文件完整性监控

3. **跨平台开发**
   - 条件编译技术
   - 平台差异处理
   - API 兼容性考虑

4. **软件工程实践**
   - 模块化设计
   - 错误处理
   - 文档编写
   - 构建系统

## 与真实 Fil-C 的关系

虽然这个项目被称为 "Fil-C Inspired"，但由于无法访问真实的 Fil-C 源码，它主要实现了类似的概念：

- **文件完整性监控**：核心功能相似
- **沙盒执行环境**：概念相似但实现简化
- **安全优先设计**：设计理念一致

## 扩展可能性

如果要在完整功能上继续开发，可以考虑：

1. **增强安全功能**
   - 实现更多系统调用过滤规则
   - 添加网络访问控制
   - 实现更精细的权限管理

2. **改进监控算法**
   - 使用更强的哈希算法（如 SHA-256）
   - 实现增量监控
   - 添加配置文件监控

3. **用户界面改进**
   - 图形界面版本
   - 配置文件支持
   - 更详细的报告格式

4. **性能优化**
   - 异步事件处理
   - 内存使用优化
   - 缓存机制

## 总结

FileSandbox 项目成功展示了一个基于 Fil-C 概念的文件完整性监控沙盒系统的核心功能。虽然在非 Linux 平台上功能受限，但它提供了一个良好的学习基础，展示了系统编程和安全编程的多个重要概念。项目具有良好的模块化设计，为未来的扩展奠定了基础。