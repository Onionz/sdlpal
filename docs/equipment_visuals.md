# 《仙剑奇侠传1》新装备图标视觉设计方案与素材清单

> **配套文档**：[equipment_redesign.md](./equipment_redesign.md)、[skill_visuals.md](./skill_visuals.md)  
> **技术基准**：严格对齐 Steam 正版 98 柔情篇 `BALL.MKF` 与 `PAT.MKF`（Palette 0）规格：
> - **像素尺寸**：`48 × 47`（透明背景，居中显示于 `DATA.MKF` 卷轴格 `SPRITENUM_ITEMBOX` 暖米褐底色 `#988D6F` 内）；
> - **调色板约束**：全部 26 件现役 `48×47` 像素图已严格量化至 PAL98 原版 256 色 `PAT.MKF` 0 号调色板（`offPal = 0`，可直接无损编码为 PAL RLE 供外挂引擎加载，不改 Steam 原文件）；
> - **美术风格**：延续 1995/1998 大宇传统工笔/矿彩像素风，深色轮廓收边以保证在米褐卷轴底色上的高对比辨识度，拒绝现代塑料高光与发散光晕。

---

## 1. 总览预览图

- **第一批高清概念原画总览（01~17，其中 05 已作废）**：[hd_overview_17.png](../assets/equipment_icons/previews/hd_overview_17.png)
- **第一批 PAL98 实机卷轴格对比总览**：[pixel48x47_ingame_comparison.png](../assets/equipment_icons/previews/pixel48x47_ingame_comparison.png)
- **第二批高清原画总览（18~27，共 10 件）**：[hd_overview_batch2_10.png](../assets/equipment_icons/previews/hd_overview_batch2_10.png)
- **第二批 PAL98 实机 `48×47` 像素预览（18~27）**：[pixel48x47_batch2_10.png](../assets/equipment_icons/previews/pixel48x47_batch2_10.png)

---

## 2. 第一批新增核心补档装备（现役 10 件；原 05 `圣巫骨杖` 已作废，阿奴终极杖直接使用原版 `冥蛇杖`）

| 序号 | 装备名 | 部位 / 归属 | 视觉造型与色调设计 | 配套参照 | 高清 PNG | 48×47 像素 PNG |
| :---: | :--- | :---: | :--- | :--- | :--- | :--- |
| 01 | **桃木杖** | 法杖 · `灵` *(前期)* | 朴素自然弯曲的红褐桃木手杖，杖首自然弯钩系淡粉素绸带与两朵小桃花，克制质朴贴合仙灵岛前期定位 | 衔接 `青蛇杖` | [hd](../assets/equipment_icons/hd/01_taomuzhang.png) | [48×47](../assets/equipment_icons/pixel48x47/01_taomuzhang.png) |
| 02 | **灵木杖** | 法杖 · `灵` *(中前期)* | 润泽深褐带青苔灵韵的古木杖身，古铜箍环托起双叉木枝轻拢一颗淡碧灵珠，自然过渡至 `青蛇杖` | 衔接 `青蛇杖` | [hd](../assets/equipment_icons/hd/02_lingmuzhang.png) | [48×47](../assets/equipment_icons/pixel48x47/02_lingmuzhang.png) |
| 03 | **女娲双剑** | 双剑 · `灵` *(终局)* | 平行斜列成对古朴汉剑，银白剑身嵌青碧蛇纹血槽，古金与翠玉盘蛇护手配翠柄绯穗，庄严神圣 | 升级 `双龙剑` / 呼应 `天蛇杖` | [hd](../assets/equipment_icons/hd/03_nuwa_shuangjian.png) | [48×47](../assets/equipment_icons/pixel48x47/03_nuwa_shuangjian.png) |
| 04 | **白玉龙骨鞭** | 长鞭 · `月` *(终局)* | 醒目 S 形盘绕（延续原版鞭类构图），羊脂白玉雕琢节节龙脊骨、古金扣环相连，左上白玉龙头绯金缠柄、右下鎏金龙尾尖刺 | 升级 `金蛇鞭` / `赤练鞭` | [hd](../assets/equipment_icons/hd/04_baiyu_longgubian.png) | [48×47](../assets/equipment_icons/pixel48x47/04_baiyu_longgubian.png) |
| 06 | **梦华天蛇冠** | 头戴 · `灵` *(终局)* | 古金与翡翠莲瓣镂空发冠，对称双首天蛇昂扬拱卫中央青碧圣灵明珠，两侧垂缀翠玉珠苏，尽显女娲圣女威仪 | 对标 `冲天冠` / 呼应 `圣灵珠` | [hd](../assets/equipment_icons/hd/06_menghua_tiansheguan.png) | [48×47](../assets/equipment_icons/pixel48x47/06_menghua_tiansheguan.png) |
| 07 | **金凤云冠** | 头戴 · `月` *(终局)* | 鎏金唐风战冠，双翼如祥云凌空上扬，冠心嵌朱红宝石凤翎，利落飒爽，与 `skill_visuals.md` 九天玄女法相呼应 | 对标 `冲天冠` | [hd](../assets/equipment_icons/hd/07_jinfeng_yunguan.png) | [48×47](../assets/equipment_icons/pixel48x47/07_jinfeng_yunguan.png) |
| 08 | **白苗银冠** | 头戴 · `奴` *(终局)* | 云南大理白族少女风轻盈镂空雪花银发冠，冠心立展翅镂空银蝶（嵌洱海松石蓝珐琅与细珍珠），两侧饰银雕山茶花并对称垂落细银链步摇与小银铃，与原版红白布帽 `珍珠冠` 及另两顶终极女冠（绿/金）形成鲜明区分 | 升级 `珍珠冠` | [hd](../assets/equipment_icons/hd/08_baimiao_yinguan.png) | [48×47](../assets/equipment_icons/pixel48x47/08_baimiao_yinguan.png) |
| 09 | **玄女霓裳** | 披挂 · `月` *(终局)* | 凌空舒卷的素白绯金唐风披风与飘逸披帛，外层珠白淡霞锦缎镶古金云边、内衬明艳朱红丝绸，肩扣鎏金凤扣 | 补齐四主角终极披风（对标 `圣灵/龙纹/凤纹披风`） | [hd](../assets/equipment_icons/hd/09_xuannv_nishang.png) | [48×47](../assets/equipment_icons/pixel48x47/09_xuannv_nishang.png) |
| 10 | **凌波神靴** | 脚穿 · `月` *(终局)* | 珠白配湛蓝绣云纹高筒女侠战靴，鞋口古金云浪镶边，靴底踏简洁青白水波飞浪纹，凸显全游戏第一身法轻盈感 | 对标 `步云靴` / `魅影神靴` | [hd](../assets/equipment_icons/hd/10_lingbo_shenxue.png) | [48×47](../assets/equipment_icons/pixel48x47/10_lingbo_shenxue.png) |
| 11 | **青龙碧血玉** | 佩带 · `月` *(终局)* | 深翠古玉璧高浮雕盘踞青龙，玉质自然沁染一抹惊艳血红丝纹（碧血），上悬朱红盘长结、下垂精致红穗，体现林家先祖古物厚重感 | 对标 `圣灵珠` / `金罡珠` | [hd](../assets/equipment_icons/hd/11_qinglong_bixueyu.png) | [48×47](../assets/equipment_icons/pixel48x47/11_qinglong_bixueyu.png) |

---

## 3. 6 件「刀改剑 / 双剑」重绘设计表（对应 `equipment_redesign.md` 第 3.1 节）

| 序号 | 原版 ID & 原名 → 新名 | 归属 | 重绘要点与风格衔接 | 原图问题 | 高清 PNG | 48×47 像素 PNG |
| :---: | :--- | :---: | :--- | :--- | :--- | :--- |
| 12 | ID 167 `短刀` → **短剑** | `逍月` | 简朴精悍的双刃直短剑，锻钢中脊、窄古铜格、粗布缠木柄，契合余杭镇初期兵器气质 | 原图为插在木砧板上的小直刀 | [hd](../assets/equipment_icons/hd/12_duanjian.png) | [48×47](../assets/equipment_icons/pixel48x47/12_duanjian.png) |
| 13 | ID 169 `大刀` → **重铁剑** | `逍` | 宽厚沉稳的双刃重型直铁剑，深铁灰血槽配亮钢剑刃、铆钉厚铁格与重铁首，呼应偏防定位 | 原图为单刃砍刀 | [hd](../assets/equipment_icons/hd/13_zhongtiejian.png) | [48×47](../assets/equipment_icons/pixel48x47/13_zhongtiejian.png) |
| 14 | ID 172 `红缨刀` → **红缨剑** | `逍月` | 利落双刃亮银直剑配云纹铜格，剑首拖曳一抹灵动翻飞的朱红大剑穗，保留“红缨”经典意象 | 原图为带红缨的弯背大刀 | [hd](../assets/equipment_icons/hd/14_hongyingjian.png) | [48×47](../assets/equipment_icons/pixel48x47/14_hongyingjian.png) |
| 15 | ID 176 `芙蓉刀` → **芙蓉双剑** | `灵` | 交叉成 X 形的成对纤细直剑（呼应原版 `仙女剑`），古铜芙蓉花瓣格、藕粉素白缠柄与双绯带 | 原图为双弯短刀 | [hd](../assets/equipment_icons/hd/15_furong_shuangjian.png) | [48×47](../assets/equipment_icons/pixel48x47/15_furong_shuangjian.png) |
| 16 | ID 177 `柳月刀` → **柳月双剑** | `灵` | 平行斜列的修长柳叶尖直双剑，清冷月银微泛淡青光，弯月银金护手配柳青剑柄，自然衔接 `双龙剑` | 原图为双宽刃弯刀 | [hd](../assets/equipment_icons/hd/16_liuyue_shuangjian.png) | [48×47](../assets/equipment_icons/pixel48x47/16_liuyue_shuangjian.png) |
| 17 | ID 180 `凤鸣刀` → **凤鸣剑** | `月` | 锁妖塔中后期名剑，淡金银直剑身雕羽纹，古金展翅凤凰护手嵌红宝、绯红剑柄配金凤尾饰，气格精准对标 `七星剑`/`磐龙剑` | 原图为单刃凤首大刀 | [hd](../assets/equipment_icons/hd/17_fengmingjian.png) | [48×47](../assets/equipment_icons/pixel48x47/17_fengmingjian.png) |

---

## 4. 第二批新增与改名重绘设计表（18~27，共 10 件）

| 序号 | 装备名（含原版对照） | 部位 / 归属 | 视觉造型与色调设计 | 高清 PNG | 48×47 像素 PNG |
| :---: | :--- | :---: | :--- | :--- | :--- |
| 18 | **银丝软鞭** *(新增)* | 长鞭 · `月` *(2阶前期)* | S 形盘绕银白编丝软鞭，象牙银缠柄配莲纹银坠穗，清雅凌厉 | [hd](../assets/equipment_icons/hd/18_yinsi_ruanbian.png) | [48×47](../assets/equipment_icons/pixel48x47/18_yinsi_ruanbian.png) |
| 19 | **赤练鞭** *(新增)* | 长鞭 · `月` *(3阶后期)* | S 形盘绕朱红赤练编鞭，镶古金扣环与红绸鞭穗，呼应林月如飒爽气质 | [hd](../assets/equipment_icons/hd/19_chilian_bian.png) | [48×47](../assets/equipment_icons/pixel48x47/19_chilian_bian.png) |
| 20 | **素纱披肩** *(新增)* | 披挂 · `灵` *(1阶)* | 轻盈半透雪白淡青素纱披帛，婉约清纯，贴合仙灵岛初期 | [hd](../assets/equipment_icons/hd/20_susha_pijian.png) | [48×47](../assets/equipment_icons/pixel48x47/20_susha_pijian.png) |
| 21 | **青莲披纱** *(新增)* | 披挂 · `灵` *(3阶)* | 碧青莲瓣绣纹流纱披风配淡玉领扣，自然衔接 `圣灵披风` | [hd](../assets/equipment_icons/hd/21_qinglian_pisha.png) | [48×47](../assets/equipment_icons/pixel48x47/21_qinglian_pisha.png) |
| 22 | **飞燕披风** *(新增)* | 披挂 · `月` *(2阶)* | 绯红配米白丝绸短披风，领口古铜飞燕扣，轻捷利落 | [hd](../assets/equipment_icons/hd/22_feiyan_pifeng.png) | [48×47](../assets/equipment_icons/pixel48x47/22_feiyan_pifeng.png) |
| 23 | **锦绣衣** *(重绘 · 原 ID 214 罗汉袍)* | 身穿 · `月` *(1阶)* | 粉桃米白苏绣云纹立领侠女锦衣配绯红束腰，彻底替换原僧袍 | [hd](../assets/equipment_icons/hd/23_jinxiuyi.png) | [48×47](../assets/equipment_icons/pixel48x47/23_jinxiuyi.png) |
| 24 | **银鳞软甲** *(重绘 · 原 ID 215 铁鳞甲)* | 身穿 · `月` *(3阶)* | 贴身亮银细鳞女侠软甲配深靛紫内衬与金腰带，轻盈飒爽 | [hd](../assets/equipment_icons/hd/24_yinlin_ruanjia.png) | [48×47](../assets/equipment_icons/pixel48x47/24_yinlin_ruanjia.png) |
| 25 | **云纹鹤氅** *(重绘 · 原 ID 230 菩提袈裟)* | 披挂 · `逍` *(3阶)* | 烟青素白道家云纹鹤氅配白羽领缘，纯蜀山道风去佛化 | [hd](../assets/equipment_icons/hd/25_yunwen_hechang.png) | [48×47](../assets/equipment_icons/pixel48x47/25_yunwen_hechang.png) |
| 26 | **青云履** *(重绘 · 原 ID 240 武僧靴)* | 脚穿 · `逍` *(2阶)* | 青灰素白卷云纹道家侠客靴，清爽利落去僧鞋风 | [hd](../assets/equipment_icons/hd/26_qingyunlv.png) | [48×47](../assets/equipment_icons/pixel48x47/26_qingyunlv.png) |
| 27 | **银铃履** *(重绘 · 原 ID 239 铁履)* | 脚穿 · `奴` *(3阶)* | 黛青配绛红苗绣短靴，靴口镶白苗银饰与一圈叮当银铃 | [hd](../assets/equipment_icons/hd/27_yinlinglv.png) | [48×47](../assets/equipment_icons/pixel48x47/27_yinlinglv.png) |

---

## 5. 外挂引擎接入状态（已完成）

已按零侵入方式完整接入外挂引擎（不修改任何 Steam 原版 `BALL.MKF` 文件）：
1. **无损编码为 PAL RLE**：通过 [gen_equipicons_header.ps1](../scripts/gen_equipicons_header.ps1) 将全部 **26 张**现役 `48×47`（`PAT.MKF` Palette 0）像素 PNG 无损编码为内嵌 RLE 字节表 [equipicons_data.h](../equipicons_data.h)（共 `23,200` 字节，单张最大 `1,469` 字节，全部 `maxErr=0` 并通过逐像素往返校验）；
2. **统一外挂图标读取入口**：在 [skillredesign.h](../skillredesign.h) / [skillredesign.c](../skillredesign.c) 通过 `PAL_SkillGetCustomItemBitmapByName` 与 `PAL_SkillLoadItemBitmap`，在 `EnableSkillRedesign=1` 时自动匹配全部 15 件新增装备及 11 件改名重绘装备（同时兼容原版 `短刀`/`大刀`/`红缨刀`/`芙蓉刀`/`柳月刀`/`凤鸣刀`/`罗汉袍`/`铁鳞甲`/`菩提袈裟`/`武僧靴`/`铁履` 及简繁名称），关闭开关时 100% 回退原版 `BALL.MKF`；
3. **全场景渲染接入**：已替换全部 6 处 `fpBALL` 道具图标加载点——[itemmenu.c](../itemmenu.c)（背包）、[uigame.c](../uigame.c)（状态栏/道具使用/商店买卖/装备界面共 4 处）与 [script.c](../script.c)（脚本宝箱/获得弹窗）；
4. **单元测试与编译校验**：已在 [test_skillredesign.cpp](../tests/test_skillredesign.cpp) 的 `CustomEquipIconsLookupDimensionsAndRLEBlit` 覆盖全部 26 件图标（并验证已作废的 `圣巫骨杖` 不再覆写），同步重编 [sdlpal.exe](../build/sdlpal.exe) 与 [sdlpal-tests.exe](../build/sdlpal-tests.exe)。
