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
├─ python/
│  └─ tools/
│     └─ detect_chinese_names.py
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

也可以直接使用根目录脚本：

```powershell
.\run-demo.ps1
```

## 运行

常见生成器下，可执行文件通常位于以下位置之一：

- `build\bin\Release\cpp17_filesystem_path_demo.exe`
- `build\bin\cpp17_filesystem_path_demo.exe`

运行后程序会逐个打印案例的输入类型、输入内容、构造结果以及 `path` 的关键信息。

## 使用脚本按 demo 构建并运行

列出当前已注册的 demo：

```powershell
.\run-demo.ps1 -List
```

构建并运行某个 demo：

```powershell
.\run-demo.ps1 -Demo filesystem_path
```

只构建，不运行：

```powershell
.\run-demo.ps1 -Demo filesystem_path -BuildOnly
```

也可以自定义构建目录和配置：

```powershell
.\run-demo.ps1 -Demo filesystem_path -BuildDir build -Config Release
```

## 说明

- `std::filesystem::path` 接受一个字符串，不代表该字符串一定是操作系统层面可用的合法路径。
- 在 Windows 上，窄字符串的行为与当前工具链、源码编码和标准库实现有关；宽字符串通常更适合作为对照。
- demo 以“观察行为”为主，不把某个实现相关结果误当成标准保证。

## Python 工具

用于检测指定路径下，文件或文件夹名称中是否包含中文字符：

```powershell
python .\python\tools\detect_chinese_names.py
```

也可以显式指定目标路径：

```powershell
python .\python\tools\detect_chinese_names.py D:\some\path
```

默认扫描脚本所在目录；报告只输出名称中包含中文字符的文件和文件夹，未命中的项目不会出现在报告里，并会额外标出命中的中文字符，方便快速识别。

脚本会把汉字、常见 CJK 标点以及全角字符（例如 `！`）都视为命中项。

运行测试：

```powershell
python -m unittest discover -s .\python\tests
```

