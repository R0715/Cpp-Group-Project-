# #6 Windows 发布验证

环境为 Windows x64、MSVC 19.51.36248、Qt 6.11.1 msvc2022_64、CMake 4.3.1-msvc1、Ninja 1.12.1、PowerShell 7.6.9。使用 VS x64 开发者命令行。确认 cl、Ninja、CMake 和 pwsh 可用，保留开发者环境 PATH。按本机 Qt 安装路径调整参数。

~~~powershell
pwsh -NoProfile -File scripts/package.ps1 -QtRoot C:\Qt\6.11.1\msvc2022_64
~~~

每次在 out 下创建新的 release 目录。脚本从源码构建、部署依赖、压缩和解压，最后输出 Verified 和压缩包路径。不要单独复制 exe。

## 本机记录

- Windows PowerShell 5.1 阻止脚本执行，使用本机 PowerShell 7。最初覆盖 PATH 后找不到 cl，保留开发者命令行环境后构建成功。
- Release 链接完成。解压验证 qwindows.dll、qgif.dll、qsqlite.dll 和 vcruntime140.dll，启动子进程时 PATH 仅含 Windows 系统路径。
- --self-test 返回 0，输出 SAVE PASS 和 PASS，覆盖 9 组 AI 决策、存档、战绩、界面构造与三次击倒。
- 另用无参数入口启动，进程运行 3 秒且响应正常后结束。本次为同机自动检查，未人工点击界面。

## 交叉验收

另一台 Windows 电脑上解压，双击 Arena 下的 PokemonBattleSimulator.exe。创建测试档案，选队、换人、保存、恢复，结束后打开战绩及回放。请在 PR 写明系统版本、结果和异常截图。
