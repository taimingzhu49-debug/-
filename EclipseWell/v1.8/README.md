# 长夜复明 · 引光版 1.8

三维光学解谜游戏，使用 C++17、OpenGL 和 SFML。通过日蚀井、光谱温室、日晷阵列后，可以在番外《余晖》中调节透镜，寻找隐藏回波。

| 下载 | 打开方式 |
| --- | --- |
| [Windows x64 试玩包](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-v1.8/EclipseWell-v1.8-Windows.zip) | 完整解压，双击 `Windows/EclipseWell.exe`。需要支持 OpenGL 3.3 兼容上下文的显卡驱动及微软雅黑字体。 |
| [源码与运行包](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-v1.8/EclipseWell-v1.8.zip) | 包含本版工程、程序、依赖和技术说明。 |
| [互动展示与试玩](https://github.com/taimingzhu49-debug/-/releases/download/eclipse-well-v1.8/EclipseWell-v1.8-Showcase.zip) | 完整解压，用桌面浏览器打开 `验收演示.html`。两段录像包含通关解法和结局。 |

## 操作

- **Tab** 切换第一人称与俯视视角。
- **G** 放大实时监看，按住鼠标左键横拖可调节选中的设备。开始走动后自动收起。
- **L** 逐段追光，查看交点、光路和接收功率。
- **V** 在日晷阵列远程查看上游温室，观察光路联动。

## 开发

在本目录使用 Visual Studio 2022 和 CMake 构建 Windows x64 版本。只验证光学与机关时，第一条命令可附加 `-DONLY_OPTICS=ON`。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

[技术说明](技术说明.md) · [光路计算](src/optics.hpp) · [实时监看](src/telemetry.inl) · [自动测试](src/test.cpp) · [SFML 许可](SFML-LICENSE.md)
