# Tee 3D — 原生 Windows 对战 Demo

一个模块化的原生 Windows C++ / Direct3D 11 3D 对战 demo。渲染、角色与武器表现、游戏逻辑、Win32 相对鼠标输入和资源图集各自在独立源文件中实现；不使用网页容器或第三方游戏引擎。

## 构建与运行

需要 Visual Studio 2022（安装“使用 C++ 的桌面开发”组件）及 Windows 10/11 SDK。在项目目录运行：

```bat
build.bat
build\Release\tee3d.exe
```

CMake 会把 `resources` 目录复制到 exe 旁边；启动时无需把工作目录切换到项目根目录。

## 操作

- `WASD` 移动，`Space` 跳跃
- 鼠标相对移动瞄准；光标由游戏捕获，失去窗口焦点时恢复
- 左键开火，右键发射/牵引钩子
- 滚轮或 `1`–`5` 切换武器
- `F5` 切换第三人称 / 第一人称（默认第三人称）
- `Tab` 查看战况，`Esc` 退出

## Demo 内容

采用 Teeworlds 原版 `default` Tee 及游戏 atlas 资源，提供开阔的测试 baseplate、红蓝 bot、武器与拾取物，以及玩家/bot 对战和重生玩法。可执行文件旁的 `resources` 目录包含所需贴图及其授权说明。
