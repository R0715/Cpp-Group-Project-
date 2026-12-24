# 开发与验证记录

## 1. 需求与分工

小组选定基于 C++17、Qt 6 和 SQLite 的 3v3 宝可梦对战模拟器，重点完善三档对战 AI、战斗分析、历史复盘、存档修复以及 Windows 独立运行包。课程允许使用 GitHub，故以 GitHub 为代码托管与协作平台。

- 赵雨睿（组长）：计划负责界面、统计、战绩管理与复盘的验证，统筹需求和交叉评审。
- 饶浩楠：计划负责战斗引擎、AI 策略、存档和发布包的验证。
- 计划分工各 50%，实际完成情况以提交、Issue、PR、测试及评审记录为准。

## 2. AI 辅助开发过程与证据

使用 Codex 辅助实现、定位异常、提出修改方案并编写回归测试。以下记录整理自已有开发摘要、代码和真实 PR；过程描述为问题与取舍的归纳，并非补造的原始聊天逐字稿。AI 生成的建议需要通过实际程序、测试结果和组员评审核实。

### 2.1 问题反馈与迭代修正

| 问题或反馈 | 方案取舍与修正 | 验证结果及证据 |
|---|---|---|
| 重新初始化存档会覆盖血量和回合；只检查读档成功不足以发现状态偏差 | 不重新开始对战；在临时对象中读取、校验，通过后才切换活动战斗。主动改变当前 HP 后再加载，避免原值未变的假通过 | [Issue #4](https://github.com/R0715/Cpp-Group-Project-/issues/4)、[提交 0d530db](https://github.com/R0715/Cpp-Group-Project-/commit/0d530db)、[存档回归记录](https://github.com/R0715/Cpp-Group-Project-/blob/efcb6770c01d4d5dab4db5ea1c0bdd1cbe9ffc26/docs/save-checks.md)：连续两次恢复至 17 HP；错误档案、位翻转、截断均拒绝加载且保留原局。代码：`src/backend/game_engine.cpp` 中的 `GameEngine::resume`。 |
| 三档 AI 的测试若使用完全随机行为，结果难复现；若固定实战随机源，又破坏正常游戏体验 | 只在测试中固定决策随机源（种子 42），真实游戏保留系统随机源。入门档断言动作合法，不把一次随机选择固定为规则；标准和挑战档比较属性与先手等因素 | [Issue #2](https://github.com/R0715/Cpp-Group-Project-/issues/2)、[提交 2602093](https://github.com/R0715/Cpp-Group-Project-/commit/2602093)、[三档决策验收](https://github.com/R0715/Cpp-Group-Project-/blob/efcb6770c01d4d5dab4db5ea1c0bdd1cbe9ffc26/docs/ai-checks.md)：3 种局面 × 3 档，覆盖属性免疫、低血量换人和先手击倒。 |
| 独立解压后，标准策略可能因为首个可学招式得分偏低而换人，导致测试偶发失败 | 不为了让测试通过而改变实际选招逻辑；改用对目标为中性且评分足够的撞击作为测试输入，使断言和被测目标一致 | [初始开发记录 790c43e](https://github.com/R0715/Cpp-Group-Project-/commit/790c43e)；后续 [PR #7](https://github.com/R0715/Cpp-Group-Project-/pull/7) 扩展为固定场景测试。 |
| 重放若再次模拟，会受随机数影响，展示的动作可能与实际历史不同 | 复盘直接读取已有事件和完整日志，不重新随机计算；AI 计划与实际执行的招式、换人分别记录 | [Issue #3](https://github.com/R0715/Cpp-Group-Project-/issues/3)，`src/backend/battle.cpp` 的事件记录与 `src/review.cpp` 的 SQLite 历史、事件展示；自测覆盖复盘。 |
| 理论伤害可能超过剩余 HP，使战斗统计偏高 | 统计目标实际 HP 的变化，而不是计算出的理论伤害 | [Issue #3](https://github.com/R0715/Cpp-Group-Project-/issues/3)，`src/backend/battle.cpp`、`src/checks.cpp`：将三个目标各置为 1 HP 后连续击倒，断言直接伤害合计为 3、击倒数为 3、只发出一次胜利信号。 |
| 账号同名重建可能读取已删除账号的历史战绩 | SQLite 查询和删除均带账号条件，删除账号时同步清理其战绩；不把不同账号的记录混用 | [Issue #5](https://github.com/R0715/Cpp-Group-Project-/issues/5)，`src/review.cpp`、`src/checks.cpp`：A 有记录时 B 为 0，删除 A 的战绩后 A 为 0。 |
| 只复制 exe 不能保证独立运行，离屏插件缺失也会导致自测启动失败 | 用 Qt Windows 插件随包部署；脚本在新目录构建并解压复验，隔离开发工具 PATH 后自测。保留构建所需开发环境，不把个人本地档案打入运行包 | [Issue #6](https://github.com/R0715/Cpp-Group-Project-/issues/6)、[提交 efcb677](https://github.com/R0715/Cpp-Group-Project-/commit/efcb677)、[Windows 发布验证](https://github.com/R0715/Cpp-Group-Project-/blob/efcb6770c01d4d5dab4db5ea1c0bdd1cbe9ffc26/docs/windows-checks.md)：自测退出码 0，输出 SAVE PASS 和 PASS；同机无参数入口运行正常，另一台 Windows 的人工操作验收仍需记录。 |

以上案例体现了从异常发现、AI 辅助分析、方案调整到回归验证的迭代过程。具体提交的 AI 辅助信息见 [PR #7 的提交记录](https://github.com/R0715/Cpp-Group-Project-/pull/7/commits)，其中相关提交带有 Assisted-by: Codex 标记。

## 3. 组长与 AI 的交互反馈记录

以下为 2026-12-24 组长实际与 ChatGPT 沟通过程的摘要，保留任务、反馈、判断和处理结果，不把原本没有执行的测试写成已完成。

| 阶段 | 组长输入或反馈 | AI 回复与人工判断 | 处理结果 |
|---|---|---|---|
| 交付自查 | 提供仓库链接及课程要求，说明 PPT 仍由队友制作，要求先核对其余内容 | AI 对照源码结构、开发记录、分支、Issue 和 PR，指出项目主体齐备，但 PR 仍待评审、迭代证据需要更具体；Gitee 与 GitHub 存在要求差异 | 组长确认教师已经允许 GitHub，不需要为平台差异迁移仓库；要求直接完善开发记录并说明评审步骤。 |
| 交叉评审 | 组长询问 PR 评审如何操作，随后反馈已审核并要求核验 | AI 提供 Files changed、Review changes、Submit review 的操作指引，强调根据实际检查选择批准、评论或要求修改；不代替同学做评审或虚构测试 | 已发起实际评审，具体状态、评论与后续合并以 [PR #7](https://github.com/R0715/Cpp-Group-Project-/pull/7) 页面为准。 |
| 开发记录完善 | 组长要求解决 DEVELOPMENT.md 的证据不足问题 | AI 依据现有开发摘要、测试记录、代码位置和真实提交补充可追溯案例，区分测试报告、实际人工判断与尚待确认事项 | 本记录增加具体问题、方案取舍、验证结果和对应链接；未补造早期聊天原文或未做的人工试验。 |

## 4. 验收与协作闭环

- [Issues](https://github.com/R0715/Cpp-Group-Project-/issues)：#1 难度界面，#2 对战决策，#3 统计复盘，#4 存档恢复，#5 SQLite 与账号隔离，#6 Windows 打包。
- 两名成员分别使用 `feature/zhao-ui-history`、`feature/rao-battle-testing` 开发，目标分支为 `develop`；验收通过后再集成至 `main`。
- [PR #7](https://github.com/R0715/Cpp-Group-Project-/pull/7) 对应 #2、#4、#6。代码审查应核对先手奖励、低血量换人、存档恢复与失败保护，并在可用的 Windows 环境复跑；对未实际运行的项目不填写通过。
- 赵雨睿负责审查战斗决策与存档恢复；饶浩楠负责审查界面、统计口径、筛选及账号隔离。每份 PR 写明复现步骤、预期、实际结果与对应改动，另一位成员在 GitHub 留下真实评审。
- 发布前，确认合并状态、完成的 Issue 和最新版本测试；将完整运行包的可靠下载方式与使用说明一并交付，并核对素材及依赖的许可。

## 5. 验证范围

已有自测与 Windows 发布记录是团队提交的开发证据，不等同于另一台机器的独立人工验收或全功能覆盖。分工比例属于计划值，最终贡献以双方真实提交、测试和评审记录为准。PPT 汇报应使用这些可追溯的记录，由成员说明各自实际理解与判断。
