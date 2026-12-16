NVL.DLL 说明
============

运行时目录中的 NVL.DLL（以及 x64\NVL.DLL）用于为 NP21W 提供动态 VHD / VHDX
映像的读写支持。

  原始页面：https://euee.web.fc2.com/tool/np21wnvl.html
  原始压缩包：https://euee.web.fc2.com/tool/np21wnvl.zip

  NVL.DLL       32 位版本，供 Runtime\np21w.exe 使用
  x64\NVL.DLL   64 位版本，供 64 位 NP21W 构建使用

NVL.DLL 的版权归原作者所有。原始压缩包中未附带单独的许可证文本，
如需再分发或用于商业用途，请先查阅原作者页面说明并与作者确认。
NP21W 通过 LoadLibrary(_T("NVL.DLL")) 动态加载该库；缺少 NVL.DLL 时，
固定 VHD 仍可由 NP21W 内置代码读取，动态 VHD/VHDX 将无法打开。