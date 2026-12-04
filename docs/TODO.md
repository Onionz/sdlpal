# 《仙剑奇侠传1》重设计待办清单（TODO）

> 本清单记录当前版本已确认暂缓、后续继续推进的核心模块与待补资源。

---

## 1. 紫金葫芦「三维灵葫（妖 / 毒 / 蛊）炼化」系统

- **现状**：
  - [skillredesign.c](../skillredesign.c) 仅在战斗击杀敌人后累加 `dwGourdYao`、`dwGourdDu`、`dwGourdGu` 并持久化到 `.skl` 侧车文件，**全代码库尚无任何读取、展示或消耗这三项数值的界面与炼化逻辑**。
  - 使用「紫金葫芦」目前仍执行原版 `0x0034` 脚本（[script.c](../script.c#L1514-L1568)），仅消耗原版 `gpGlobals->wCollectValue` 从 `Store[0]` 随机抽药。
  - 被动吸取目前未校验玩家是否已获得「紫金葫芦」（[fight.c](../fight.c#L767-L773)），且 `wOrigCollectValue == 0` 的人族兵卒也会被强制兜底给予 1 点灵葫值（[skillredesign.c](../skillredesign.c#L3014-L3017)）。
- **待办**：
  1. 在物品使用菜单 / 脚本 `0x0034` 接入紫金葫芦三维炼化 UI，支持查看当前 **妖灵葫 / 毒灵葫 / 蛊灵葫** 储量，并分类选择 **「炼丹药 / 炼毒物 / 炼蛊（含高阈值兑换金蚕王）」** 阶梯配方（参考 [monster_extensions.md](./monster_extensions.md#L58-L73)）。
  2. 补全被动吸取门控：仅当背包拥有「紫金葫芦」（且非 Boss）时才在战后吸取灵葫值；`wOrigCollectValue == 0` 且无扩展表配置的人族小兵不产出灵葫值。

---

## 2. 「真·全员存活 HE 结局」完整接管原版悲剧结局与过场

- **现状**：
  - [storyredesign.c](../storyredesign.c#L2285-L2290) 在终战胜利后播完 5 句大团圆 Epilogue 对话后 `return FALSE`，未拦截原版后续脚本与 [ending.c](../ending.c)（`4.avi`/`5.avi`/`6.avi`、赵灵儿牺牲、血雨、雪地林月如抱李忆如）。
- **待办**：
  1. 在 [storyredesign.c](../storyredesign.c) 与 [ending.c](../ending.c) 接入 `PAL_StoryRedesignEnabled()` 终局拦截与定制过场流程。
  2. 跳过原版灵儿阵亡/悲剧动画与雪地月如 CG，改播四人全员存活大团圆收尾画面与制作人员名单。

---

## 3. 两味民间解毒偏方补充

- **现状**：
  - [itemredesign.c](../itemredesign.c#L278-L292) 已接入 `[75] 糯米`、`[77] 盐巴`、`[87] 雄黄`，漏配了 [item_redesign.md](./item_redesign.md#L117) 提到的 `[84] 大蒜` 与 `[85] 黑狗血`。
- **待办**：
  1. 在 [itemredesign.c](../itemredesign.c) 补齐 `[84] 大蒜`、`[85] 黑狗血` 的低阶基础解毒/避毒条目。
  2. 确认战斗外保留各自原剧情触发逻辑，不破坏黑水镇/鬼阴山等原有事件判定。

---

## 4. 剧情新角色专属美术资源（立绘 / 行走图 / 战斗图）

- **已完成**：
  - **百足翁·墨千足**、**碧鳞婆婆**：已生成并切出专属像素头像（`assets/story/*_face.png`）、大地图行走图（`assets/story/*_overworld.png`）与 3 帧战斗图（`assets/story/*_battle_{idle,magic,attack}.png`），并通过 `skillvfx` PNG→RLE 加载器接入 `storyredesign.c`、`text.c`、`res.c`、`battle.c`。
  - **毒娘子（人身）**：已按原版毒娘子头像与行走图生成并切出专属 3 帧战斗图（`assets/story/duniangzi_battle_{idle,magic,attack}.png`：待机、紫雾施法、挥袖掌击），由 `PAL_StoryLoadHallMasterBattleSprite` 自动加载覆盖 `[469] 狐狸精` 占位。
  - **玄蛛精**（尚书府/黑蜘蛛林）：已按原版 `[435] 六脚蜘蛛` 造型生成并切出专属对话立绘（`assets/story/xuanzhujing_face.png`），并通过 `PAL_StoryLoadCustomFace` 在黑蜘蛛林场景及新角色测试房接入加载。
  - *(注：盖罗娇经核实原版已有独立战斗图 `501 盖罗娇1`，五毒教仪仗守卫按原版大理白苗士兵统一无头像处理，均无需额外补绘。)*
