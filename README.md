# Pokémon Battle Simulator · 3v3 智能对战与复盘

Windows x64 课程项目。解压整个运行包，启动 PokemonBattleSimulator.exe。创建本地档案，登录后选择难度，点击开始对战，配置三名队员。结束或投降后查看双方统计、逐回合复盘和完整日志。战绩中心可筛选和删除记录。再战会重新进入配队。

## 规则和边界

- 入门随机选择可用招式。标准侧重威力和属性。挑战按双方攻防、属性、本系、命中和先手击倒机会估分，低血量且输出不足时考虑换入抗性更好的队员。估算不包含全部道具和天气修正。离线运行，无需 API。
- 复盘按实际事件浏览，不重新投掷随机数。AI 计划可能因对方先手击倒而没有执行。MVP 取我方直接伤害最高的队员，同分取靠前槽位。命中按已执行招式中未报告失手的比例计算。状态伤害只见完整日志。会心和失手使用战斗日志标记。
- 档案和 SQLite 位于 Qt AppLocalDataLocation。档案仅作本地分类，无密码保护。主动保存的 dat 自选位置，需使用对应档案读取。仅打开可信存档。缺少出战位置的旧格式按首个存活队员恢复，无法补全此前事件。
- 删除账号前会一并清除对应战绩。外部 dat 不会自动清除。

## 构建和测试

在 VS x64 开发者终端使用支持 C++17 的 MSVC、CMake、Ninja 和 Qt 6 Widgets / Sql。按环境替换 Qt 路径。

~~~bat
cmake -S . -B out -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.11.1/msvc2022_64
cmake --build out
set PATH=C:\Qt\6.11.1\msvc2022_64\bin;%PATH%
out\PokemonBattleSimulator.exe --self-test
out\PokemonBattleSimulator.exe
~~~

发布时将 resources 与 exe 放在一起，用 windeployqt 部署依赖，确保有 platforms/qwindows.dll、sqldrivers/qsqlite.dll、imageformats/qgif.dll 和 MSVC 运行库。运行包为课堂测试准备，公开分发前需核对素材与依赖许可。

## 当前阶段分工计划

|成员|计划占比|任务与验收|
|---|---|---|
|赵雨睿（组长）|50%|统筹需求和界面，负责 SQLite 战绩管理与复盘，核对结算、筛选、删除和账号隔离|
|饶浩楠|50%|负责战斗引擎、AI 决策、存档及自动化测试，验证策略评分、连续读档和 Windows 打包|

两人分别建立开发分支，提交测试结果并相互审查。实际贡献按提交、测试与评审记录统计。详见[协作仓库](https://github.com/R0715/Cpp-Group-Project-/issues)。

## GitHub 协作流程

|分支|用途|
|---|---|
| main | 已通过自测的可运行版本 |
| develop | 集成通过交叉审查的改动 |
| feature/zhao-ui-history | 赵雨睿负责界面、统计与战绩 |
| feature/rao-battle-testing | 饶浩楠负责对战、存档与测试 |

每次从最新 develop 同步自己的工作分支。按 Issue 完成一项改动后，向 develop 提交 PR，正文写明关联编号、测试结果和 AI 建议取舍，由另一位成员审查。集成后运行自测，再从 develop 向 main 提交发布 PR。计划占比各 50%，验收以实际提交及评审为准。
