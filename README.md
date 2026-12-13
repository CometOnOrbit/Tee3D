# Tee 3D v0.2.1 — 原生 3D 对战演示

客户端和服务器是独立的 C++20 程序。启动客户端为本地 DM1，不会自动联网。Esc → 游戏 → 连接服务器加入「3d测试啦啦啦咯咯咯」，首位玩家创建房间，最多 8 人和 4 个训练机器人；断开连接回到本地场景。

首次运行可以直接输入昵称，或点 DDNet / Teeworlds 从当前用户的配置中读取 `player_name`。使用便携安装时可点“选择文件”手动指定 .cfg。只取昵称，不执行配置命令。名字最多 16 个字符、48 个 UTF-8 字节，之后可在 Esc → 设置 → 修改名字中更改。非组队模式统一采用 default 外观，名字显示在角色上方；地形完全遮挡时不显示。

## 源码目录

旧版 `src/` 已拆到下列目录，入口分别为 `client/main.cpp` 和 `server/main.cpp`。

- `client/`：Windows 10/11，Win32、Raw Input、Direct3D 11、XAudio2、Schannel。Visual Studio 2022 安装 C++ 桌面组件，运行 `build.bat`。分发只需 `build/Release/tee3d.exe` 与同目录的 `resources/`。
- `server/`：独立的 Linux C++ 房间进程，依赖系统 OpenSSL、pthread，不加载美术和声音，不需要 Python。Ubuntu 在安装 CMake、G++ 11+ 和 libssl-dev 后运行 `cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF`，再运行 `cmake --build build-linux --target tee3d-server`。用非 root 的 tee3d 账号启动，工作目录内需要 room.pem（证书和私钥）与 rcon.sha256（随机高熵口令的 SHA-256 十六进制校验值）。部署单元见 server/tee3d.service。更换证书后需更新 client/RoomPin.h 的 DER 指纹并重编客户端。
- `shared/`：共用场景、碰撞、视角与序列化。服务端 50 Hz 推进，客户端根据已确认输入重放尚未确认的移动、跳跃与钩索，断流时限制外推到 240 毫秒。命中、伤害和拾取由服务端结算。固定地址 127.0.0.1:21451，TCP 与 UDP 使用同一端口号。
- `tests/`：`ctest --test-dir build -C Release --output-on-failure`。room_live 为独立可选联网测试，非默认目标。仅空闲测试房间允许加 --private-check，此测试还会执行换图和移除测试玩家。
- `tools/read_dm1.py` 离线分析用户提供的 dm1.map。shared/Arena.cpp 是按图中平台、出生点和道具布局手工调整纵深的 3D 空岛版本，非通用 .map 加载器。原 Baseplate 仍可通过换图投票使用。

## 联机

- 使用固定证书指纹的 TLS/TCP 加入房间；聊天、投票、昵称、管理命令始终走此连接。服务端为每次连接分配独立的 UDP 通道，探测有回包后才使用。右上角和 Esc 菜单标明当前协议，UDP 中断时自动回退 TCP。
- 客户端每 20 毫秒独立发送输入，不等待快照。UDP 携带最近三个操作，按序号去重；服务端对每位玩家最后确认的快照做差分。首帧、过长数据或缺失基准时发送完整帧。其他玩家的移动使用短插值缓冲，只作用于显示，不改变碰撞判定。
- 可选诊断：构建 `room_live` 目标，运行 `room_live.exe --timing-udp`、`--timing`、`--timing-full` 分别测自动协商、TCP 差分、TCP 全量。每次以一位空闲玩家接收 251 帧，输出收包间隔、应用层流量和握手耗时。

## 操作

- WASD 移动；空格起跳和二段跳；相对鼠标瞄准；左键使用当前道具，右键钩索，1–5 或滚轮切换。出生只带锤子和手枪，其余需要拾取。激光直射与反弹命中均为 5 点；有甲时大于 1 点的单次伤害先扣 1 血，余下优先消耗护甲。训练机器人不主动走动，被击败后约 3 秒重生。
- F5 第一/第三人称；Ctrl + 滚轮或 +/- 调距离。Esc → 设置调音量、灵敏度、Zoom、垂直 FOV、实时数据。设置正常退出时保存至 %LOCALAPPDATA%\Tee3D\settings.txt。M 静音。
- Shift 按住移动选择表情，松开发送，回中心取消。T 聊天，Enter 发送，Esc 取消；支持中文、粘贴、滚轮查看历史。本地只显示在本机。
- Esc、切到其他窗口或最小化时暂停并释放鼠标，回到窗口需手动继续。联网时房间不会暂停。Tab 看战况。
- Esc → 游戏 → 旁观，WASD 自由移动，空格上升、Ctrl 下降。瞄准玩家后点左键，或在 Esc → 玩家列表点“跟随视角”。左右方向键切换目标，F5 切换视角，第三人称滚轮调距，右键退出跟随。目标阵亡时等待其重生。
- Esc → 发起投票：换图、踢人、移至旁观。15 秒内 F3 赞成 / F4 反对，真人过半赞成才执行，机器人不投票。离线只有本地一票。
- F1 控制台：help、status、connect、disconnect、volume、sensitivity、fps、zoom 等。管理员先输入 `rcon_auth <密码>`，然后才能使用 give all、kick ID、force_vote yes/no、map dm1/baseplate、reset、respawn。真人 ID 1–8，机器人 101–104。输入 rcon_logout 注销；断开后须重新认证。
- 客户端不包含口令。管理员本机独立存放在 %LOCALAPPDATA%\Tee3D\Admin，RCON.txt 内为完整认证指令，请勿打包分享该目录。

## 画面检查

`tee3d.exe --gallery captures` 使用客户端原生绘制路径导出场景；末尾可加 `--warp`。在项目根目录运行 `.\tools\record_demo.ps1 -OutputDir .\captures\v0.2.1`，脚本用 `--motion` 从 120 Hz 模拟逐帧渲染，合成 48 kHz 立体声音效，再调用 FFmpeg 生成 720p、30 fps 的五段慢动作和 `Tee3D-demo.mp4` 合集，不录制桌面。
