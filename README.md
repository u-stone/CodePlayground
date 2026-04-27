# CodePlayground

一个用于试验编程技巧、API 行为和不同 C++ 标准特性的 playground 项目。

当前首个 demo 为 **C++17 `std::filesystem::path`**，重点观察：

- 使用不同参数构造 `std::filesystem::path` 时会发生什么
- 空字符串、中文路径、宽窄字符串、保留字符、可疑编码输入等场景的表现
- 哪些问题发生在“构造阶段”，哪些问题只是“后续当作真实文件系统路径使用时才暴露”

## 目录结构

```text
CodePlayground/
├─ CMakeLists.txt
├─ README.md
└─ cpp/
   ├─ CMakeLists.txt
   └─ demos/
      └─ cpp17/
         └─ filesystem_path/
            ├─ CMakeLists.txt
            └─ main.cpp
```

## 构建

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## 运行

常见生成器下，可执行文件通常位于以下位置之一：

- `build\bin\Release\cpp17_filesystem_path_demo.exe`
- `build\bin\cpp17_filesystem_path_demo.exe`

运行后程序会逐个打印案例的输入类型、输入内容、构造结果以及 `path` 的关键信息。

## 说明

- `std::filesystem::path` 接受一个字符串，不代表该字符串一定是操作系统层面可用的合法路径。
- 在 Windows 上，窄字符串的行为与当前工具链、源码编码和标准库实现有关；宽字符串通常更适合作为对照。
- demo 以“观察行为”为主，不把某个实现相关结果误当成标准保证。

