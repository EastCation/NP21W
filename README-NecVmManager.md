# NP21W（Neko Project 21/W）修改版

本仓库是 Neko Project 21/W `ver.0.86 rev.108` 的源码快照，附带为 **NecVmManager PC-98 虚拟机管理器** 所做的修改。原始版权归 Neko Project 21/W 作者及各位贡献者所有，许可说明见 `LICENSES/`（尤其是 `LICENSES/LICENSE.TXT`）。

## 本仓库相对原版的修改

### 1. 内置状态栏（`win9x/statusbar.cpp`、`win9x/statusbar.h`、`win9x/statusbar_icons.inc`）

- 在 NP21W 主窗口底部显示一个由程序拥有的无边框弹出窗口（`NP2StatusBarWnd`），停靠在主窗口客户区下方；使用 GDI 绘制，不受 DirectDraw / Direct3D 渲染影响。
- 仅显示当前已配置或实际存在的设备：FDD、HDD、CD、SCSI、NET（LGY-98）、SND。
- 每个设备配有绿色空闲 / 红色活动指示灯；I/O 活动时红灯点亮并保持约 200 ms，40 ms 定时刷新。
- 图标取自 Win98SE 图标主题（GPL-2.0，16×16 PNG），转换为 32 位 DIB 数组内嵌在 `statusbar_icons.inc` 中：
  - FDD  ← `devices/16/3floppy_mount.png`
  - HDD  ← `devices/16/drive-harddisk.png`
  - CD   ← `devices/16/drive-optical.png`
  - SCSI ← `devices/16/drive-harddisk-system.png`
  - NET  ← `places/16/network-workgroup_win98.png`
  - SND  ← `devices/16/audio-speakers.png`
- 图标项目：<https://github.com/nestoris/Win98SE>。GPL-2.0 完整文本见 `LICENSES/LICENSE-SE98-GPL-2.0.TXT`，来源说明见 `LICENSES/NOTICE-SE98-ICONS.txt`。

### 2. 动态 VHD / VHDX 支持（NVL.DLL）

- `SUPPORT_VPCVHD` 与 `SUPPORT_NVL_IMAGES` 在所有工程配置中启用，`fdd/sxsihdd_nvl.c` 参与编译。
- NP21W 通过 `LoadLibrary(_T("NVL.DLL"))` 动态加载 NVL.DLL；`fdd/sxsi.c` 中当内置 `sxsihdd_open` 打开失败时回退到 `sxsihdd_nvl_open`。
- 动态 VHD 与 VHDX 由 NVL.DLL 读写；缺少 NVL.DLL 时固定 VHD 仍可由内置代码读取。
- NVL.DLL（32 位 / 64 位）**未包含在本源码仓库中**，请从原作者页面获取：<https://euee.web.fc2.com/tool/np21wnvl.html>。发布用的二进制附件中包含 32 位与 64 位 `NVL.DLL`，版权归原作者所有，详见 `LICENSES/NVL-README.txt`。
- 运行时需将 32 位 `NVL.DLL` 放在 `np21w.exe` 同目录；64 位构建使用 `x64/NVL.DLL`。

### 3. Windows Hypervisor Platform（WHPX）64 位加速构建

- 仓库已包含 `i386whpx/` 通用 WHPX 后端（`whpxcore.c`、`whpxfunc.c` 等，基于 `WinHvPlatform.dll` / `WinHvEmulation.dll`，不依赖 HAXM 专属驱动），对应工程配置 `ReleaseWHPX|x64`（预处理器定义 `SUPPORT_IA32_WHPX`）。
- `ReleaseWHPX|x64` 的编译器选项补充了 `/source-charset:.932`，避免 MSVC 在 x64 WHPX 配置下按系统代码页解析源文件中的日文注释导致语法/预处理错误。
- WHPX 不可用或创建虚拟机失败时，NP21W 会提示并自动回退到内置软件解释器运行。64 位构建需要将 64 位 `NVL.DLL` 放在 `np21w.exe` 所在目录（例如 `Runtime\x64\NVL.DLL`）。
- WHPX 后端许可见 `LICENSES/LICENSE-WHPX.txt`。

## 构建

需要 Visual Studio（v143 工具集）与 MSBuild。以 32 位 Release 为例：

```powershell
msbuild win9x\np21vs2019.vcxproj /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143
```

64 位 WHPX 加速版：

```powershell
msbuild win9x\np21vs2019.vcxproj /p:Configuration=ReleaseWHPX /p:Platform=x64 /p:PlatformToolset=v143
```

生成文件分别位于 `bin\Win32\Release\np21w.exe` 与 `bin\x64\ReleaseWHPX\np21x64w.exe`。`bin/`、`obj/` 等构建产物不纳入版本控制。

## 许可

- NP21W 本体及第三方组件许可见 `LICENSES/` 下的各文件。
- 状态栏中使用的 Win98SE 图标遵循 GPL-2.0。
- WHPX 后端（`i386whpx/`）版权归 SimK（2026）所有，许可为 BSD 2 条款，详见 `LICENSES/LICENSE-WHPX.txt`。
- NVL.DLL 为第三方二进制，未附带单独许可证文本，使用与再分发前请查阅原作者页面说明。
