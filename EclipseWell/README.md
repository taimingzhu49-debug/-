# 长夜复明 · 历史版本

这里收录了《光线密室》早期原型、两个示范关和《长夜复明》三章验收版至回信版 1.6 的源码。表格左列可在线查看代码，右列可下载相应版本的工程、程序和演示。三章验收版在本次归档中记为 v1.0。

| 源码 | 阶段 | 完整下载 |
| --- | --- | --- |
| [prototype](prototype/) | 二维与三维原型 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/LightRoom-prototypes.zip) · 125.7 MB |
| [v0.2](v0.2/) | 日蚀井技术验证 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/EclipseWell-v0.2.zip) · 28.3 MB |
| [v0.3](v0.3/) | 借光过桥示范关 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/EclipseWell-v0.3.zip) · 60.0 MB |
| [v1.0](v1.0/) | 三章验收版 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/EclipseWell-v1.0.zip) · 116.8 MB |
| [v1.1](v1.1/) | 三章验收版-音效1.1 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/EclipseWell-v1.1.zip) · 118.0 MB |
| [v1.2](v1.2/) | 引导版1.2 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/EclipseWell-v1.2.zip) · 165.0 MB |
| [v1.3](v1.3/) | 苏醒版1.3 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/EclipseWell-v1.3.zip) · 195.1 MB |
| [v1.4](v1.4/) | 追光版1.4 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/EclipseWell-v1.4.zip) · 224.7 MB |
| [v1.5](v1.5/) | 余晖版1.5 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/EclipseWell-v1.5.zip) · 257.6 MB |
| [v1.6](v1.6/) | 回信版1.6 | [下载 ZIP](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-archive-1.6/EclipseWell-v1.6.zip) · 282.3 MB |

## 运行游戏

在 Windows 上解压所选版本，保留程序旁的 DLL 和资源文件。以回信版为例，打开解压目录中的 `Windows/EclipseWell.exe`。演示视频和截图放在对应版本的「实机」文件夹。原型包中包含多个独立的试作目录。

## 从源码编译

以 v1.6 为例，在该版本目录使用 Visual Studio 2022、CMake 和 Windows x64 环境编译。各版本的技术说明记录了对应的操作与依赖。

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## 找回原始目录

从[历史版本发布页](https://github.com/taimingzhu49-debug/-/releases/tag/eclipse-well-archive-1.6)下载 11 个手动上传的 ZIP 放到同一目录，包括补充包 `EclipseWell-supplement.zip`。GitHub 自动生成的 Source code 压缩包无需放入。补充包收录早期试玩压缩包、开发截图和测试存档。

使用 Python 3.11 或以上版本，在本目录运行以下命令。第一条核验文件，第二条把原型、开发版和交付版还原到一个新目录。恢复工具不会联网或覆盖已有目录。仅需运行单个版本时，直接下载对应的 ZIP 即可。

```powershell
python archive/restore.py ./downloads
python archive/restore.py ./downloads ./restored
```

[压缩包清单](archive/packages.json)记录 SHA-256 和字节数。[文件索引](archive/files.json)按原路径记录文件的 SHA-256、字节数、来源压缩包和包内位置，包内位置留空时直接使用压缩包本身。相同内容的文件可共用一个来源。归档排除了编译缓存、实验报告、独立设计资料和 1.8 版。
