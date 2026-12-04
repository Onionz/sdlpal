# 本地协作与冲突处理规则

1. **发现代码改动冲突时，必须先询问用户再修改**
   - 修改代码、配置或数值前，如果发现目标位置已有其他对话或任务留下的改动，且与当前要做的修改存在冲突（例如已有改动把某项设为 `1`，当前任务想改为 `2`），**禁止直接覆盖、回退或擅自取舍**。
   - 必须先暂停该处修改，并向用户解释清楚以下内容，由用户决定采用哪个方案：
     - **已有改动是什么**，以及它在功能上的作用；
     - **当前拟改动是什么**，以及这样改的目的；
     - **两者的区别与影响**，请用户明确选择保留哪一个（或如何整合）。
2. **禁止误清其他对话的未提交改动**
   - 未经用户明确确认，不要执行 `git checkout -- .`、`git reset --hard`、`git clean` 等会丢弃工作区其他未提交修改的操作。

# 项目设计文档索引（Project-Visible，新对话请优先阅读）

涉及技能体系、战斗机制、数值、特效、装备、剧情重设计时，请先查阅以下项目文档：
- **技能重设计总纲 & 当前实现交接速查（v3）**：`docs/skill_redesign.md`
- **技能数值、伤害公式与熟练度门槛表**：`docs/skill_numbers.md`
- **技能视觉形象与动画演出方案**：`docs/skill_visuals.md`
- **全员不死线剧情重设计**：`docs/story_redesign.md`
- **配套装备重设计（含单剑/双剑严格划分）**：`docs/equipment_redesign.md`
- **使用类道具重设计（四轨补给、十里香聚怪与新角色预留）**：`docs/item_redesign.md`
- **经济与产出平衡重设计（商店、怪物掉落、可偷取与宝箱分工）**：`docs/economy_loot_redesign.md`
- **怪物圣属性与三维葫芦扩展**：`docs/monster_extensions.md`

> 本地运行环境提醒：当前使用 Steam 正版 98 柔情篇资源（`D:\SteamLibrary\steamapps\common\PAL\PAL98\`）+ 独立外挂引擎（`build/sdlpal.exe`、`build/sdlpal.cfg`），不改 Steam 原文件、不打包 Steam MOD；编译 `sdlpal.exe` 时需一并链接 `win32/sdlpal.rc`。
