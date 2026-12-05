# 《仙剑奇侠传1》重设计待办清单（TODO）

> 本清单记录核心模块待办与 v1.1 已完成收尾项。

---

## 1. 紫金葫芦「三维灵葫（妖 / 毒 / 蛊）炼化」系统 *(已在 v1.1 完成)*

- **已落地**：
  - [uigame.c](../uigame.c)（`PAL_PurpleGourdAlchemyMenu`）、[skillredesign.c](../skillredesign.c) 与 [script.c](../script.c) `0x0034` / [play.c](../play.c) 已接入紫金葫芦三维炼化 UI，支持查看当前 **妖灵葫 / 毒灵葫 / 蛊灵葫** 储量并分类选择 **「炼丹药 / 炼毒物 / 炼蛊（含 180 蛊兑换金蚕王）」** 阶梯配方。
  - 已补全被动吸取门控：仅背包拥有 `[270] 紫金葫芦`（且非 Boss）时才在战后吸取灵葫值；`wOrigCollectValue == 0` 且无扩展表配置的人族小兵不再产出灵葫值。

---

## 2. 「真·全员存活 HE 结局」完整接管原版悲剧结局与过场 *(已在 v1.1 完成)*

- **已落地**：
  - [storyredesign.c](../storyredesign.c)、[ending.c](../ending.c) 与 [script.c](../script.c) 已接入 `PAL_StoryShouldUseHappyEnding()` 终局拦截与 `PAL_PlayHappyEndingSequence()` 定制过场流程。
  - 彻底跳过原版 `4.avi` / `5.avi` / `6.avi`、灵儿阵亡动画、血雨与雪地月如 CG，改播四人全员存活大团圆收尾画面与制作人员名单。

---

## 3. 两味民间解毒偏方补充 *(已在 v1.1 完成)*

- **已落地**：
  - [itemredesign.c](../itemredesign.c) 已补齐 `[84] 大蒜`、`[85] 黑狗血` 的低阶基础解毒与 2 回合 `+35` 避毒条目，并完整保留战斗外黑水镇/鬼阴山原有事件判定。

---

## 4. 剧情新角色专属美术资源（立绘 / 行走图 / 战斗图）

- **已完成**：
  - **百足翁·墨千足**、**碧鳞婆婆**：已生成并切出专属像素头像（`assets/story/*_face.png`）、大地图行走图（`assets/story/*_overworld.png`）与 3 帧战斗图（`assets/story/*_battle_{idle,magic,attack}.png`），并通过 `skillvfx` PNG→RLE 加载器接入 `storyredesign.c`、`text.c`、`res.c`、`battle.c`。
  - **毒娘子（人身）**：已按原版毒娘子头像与行走图生成并切出专属 3 帧战斗图（`assets/story/duniangzi_battle_{idle,magic,attack}.png`：待机、紫雾施法、挥袖掌击），由 `PAL_StoryLoadHallMasterBattleSprite` 自动加载覆盖 `[469] 狐狸精` 占位。
  - **玄蛛精**（尚书府/黑蜘蛛林）：已按原版 `[435] 六脚蜘蛛` 造型生成并切出专属对话立绘（`assets/story/xuanzhujing_face.png`），并通过 `PAL_StoryLoadCustomFace` 在黑蜘蛛林场景及新角色测试房接入加载。
  - *(注：盖罗娇经核实原版已有独立战斗图 `501 盖罗娇1`，五毒教仪仗守卫按原版大理白苗士兵统一无头像处理，均无需额外补绘。)*
