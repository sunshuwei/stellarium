# Historical Star Catalogs plug-in

古星表数据与坐标可视化插件：把 JSON 星表（中国古代星表、西方历史星表）
加载为天球上的标识与名称标签，用于研究中西方古代恒星观测数据。

This plug-in is the stand-alone version of the coordinate visualisation
that used to live in the search dialog of the
`chinese-skyculture-enhancement` branch (maintainer: 观津邀月 /
Kwantsin, <https://github.com/Guanjin0562>).  On that branch the feature
was spread over the core `SearchDialog`, `CustomObjectMgr` /
`CustomDataObject` and a top-level `starcatalog/` directory.  Here it is
a single static plug-in on top of upstream `master`: the only core
changes are the two registration lines (`ADD_PLUGIN` in the top-level
`CMakeLists.txt` and `Q_IMPORT_PLUGIN` in `src/core/StelApp.cpp`).

## 功能

- 工具栏（底部工具栏插件组，与其他自带插件并列）有插件自己的图标按钮（十字+圆圈+星，SVG 资源
  在 `resources/`），点击打开/关闭对话框；也可在配置窗口的插件页
  启用/配置。
- 对话框按自带插件的风格分为「星表 / 星表编辑 / 手动标星 / 关于」四个标签页。
- 星表列表按 `starcatalog/_catalog_list.json` 的 `files` 顺序显示
  （以 `#` 开头的条目按原实现因文件不存在而跳过）；没有该文件时
  按文件名列出目录中的 JSON。
- 多选批量加载、「清屏并加载选中文件」、「清屏（星表）」、全选/
  取消全选、更新列表；「打开星表目录」打开数据目录，双击条目或
  「定位选中文件」在文件管理器中定位对应 JSON（不再直接打开
  .json 文件，见下「打开文件夹闪退」）。
- 导入任意坐标 JSON 文件（原「加载座标数据」）。
- 手动标星：手动添加/删除单个星位标识并保存为 JSON，见下节。
- 星表编辑：不用直接改 JSON，在表格里编辑星表条目，见下节。
- 星表分「软件自带」与「用户自定义」两类；导入的 JSON、手动标星
  保存的文件、编辑器另存的文件都归入用户自定义，存放在用户目录
  `modules/HistoricalStarCatalogs/usercatalogs/`，可删除（自带不可删）。
- 标识图标（cross/circle/dot）、颜色、大小、是否显示名称均可由
  JSON 自定义；名称原样显示，不翻译、不按空格拆分。
- 选中标识时信息面板显示星表 id、所在宿、证认（id_star）、HIP
  编号、备注及坐标。`update_search_lists: true` 的星表条目可通过
  搜索框按名查找。
- 支持的坐标系：`equatorialJ2000`、`equatorial`（含
  `equatorial_dms`）、`horizontal`、`galactic`、`supergalactic`、
  `ecliptic`、`eclipticJ2000`，以及中国传统赤道坐标
  `equatorial_cn`（入宿度/去极度）。

## 手动标星

「手动标星」标签页供文化天文学研究者/爱好者标注古代星名、民间
星名等单个位置：

- 填写星名、形状（十字/圆圈/圆点）、颜色、大小（0–7，数字越大
  标识越小）、是否显示星名、备注。
- 坐标输入：赤道坐标（J2000 或指定年份，黄经/黄纬同理）、黄道
  坐标、入宿度/去极度（选二十八宿 + 入宿度 + 去极度，周天
  365.25 度）。赤经可用 `12h34m56s` 或 `123.45°`，赤纬/黄纬可用
  `+12°34'56"` 或 `-12.5°`。指定年份时按该年份历元换算到 J2000
  显示（复用星表 `use_epoch` 的转换路径，换算期间模拟时间临时
  跳到该年份后恢复）。
- 点选添加：填好星名和样式后点「在天空中点选添加」，再在天空中
  点击即可落点；右键或 Esc 取消。点选位置按 J2000 赤道坐标记录。
- 删除单个：列表选中后「删除选中」，或在天空中选中标识后
  「删除天空中选中的」；「清除全部星位标识」只删星位标识。
  星表页的「清屏（星表）」只清星表标识，不删星位标识。
- 星位标识可按名搜索，信息面板显示星名、手动标星标记、宿/
  入宿度/去极度、坐标历元、备注与坐标。
- 「保存为 JSON...」把全部星位标识保存为与星表格式兼容的文件
  （按坐标系+年份分组，每组一部「星表」；指定年份的组带
  `epoch`/`use_epoch`，重新加载时按记录年份换算，位置一致），
  可用星表页「导入坐标 JSON」重新加载。例如：

```json
[
  {
    "id": "手动标星",
    "coordinate_system": "equatorial_cn",
    "update_search_lists": true,
    "show_names": true,
    "epoch": "J1052.0000",
    "use_epoch": true,
    "data": [
      {"name": "民间星名", "mansion": "角", "x": 8.25, "y": 59.5,
       "icon": "circle", "size": 4, "color": "ffcc00",
       "show_names": true, "note": "田野调查记录"}
    ]
  }
]
```

## 星表编辑

在「星表」页选中一部星表，点「编辑选中星表」，在「星表编辑」
标签页里直接改，不需要会写 JSON：

- 星表信息：名称、坐标系、历元、显示/显示星名/加入搜索、默认
  形状/大小/颜色、说明。文件里有多部星表时可用下拉框切换。
- 条目表格：星名、所在宿、坐标 x/y、形状、颜色、大小、显示星名、
  证认、HIP、Gaia、备注都可直接改单元格；可在选中行前/后任意
  位置插入条目（按钮或右键菜单，未选中时追加末尾，搜索过滤下
  位置同样正确），也可删除条目。
  表格只渲染可见行，并有搜索框过滤，GC1937 这类三万余条的大
  星表也能打开编辑（建议先搜索定位再改）。保存前会校验星名、
  坐标、颜色、大小、形状，错误会提示行号并定位。
- 未在界面上显示的字段（制作者、文献来源、距星表、未知字段等）
  原样保留，不会因编辑丢失。
- 保存规则：用户自定义星表直接保存覆盖；软件自带星表保存时
  另存为用户自定义星表，不覆盖自带文件。「保存并加载到天空」
  可立即验证效果。
- 兼容：0.3.0 前保存的 id 为「手工标识」的文件重新导入仍识别为
  手动标星条目；新保存的文件 id 为「手动标星」。

## 表头措辞、坐标系名称与图标配色（0.3.3 已修复）

0.3.2 实测发现三处不一致，0.3.3 修复：

- 星表编辑表格的 x/y 表头不再混排三种措辞，只显示当前坐标系
  的措辞：赤道系「赤经/赤纬」、黄道系「黄经/黄纬」、
  入宿度/去极度、地平「方位角/高度角」、银道「银经/银纬」、
  超星系「超星系经度/超星系纬度」；切换星表或坐标系时表头
  随之更新，数据字段仍是 x/y。
- 坐标系名称统一：星表编辑、手动标星、星表页 fallback 三处
  下拉框共用同一份名称映射表（赤道坐标 (J2000)、
  赤道坐标（指定年份）、赤道坐标（度分秒）、黄道坐标 (J2000)、
  黄道坐标（指定年份）、入宿度 / 去极度、地平坐标、银道坐标、
  超星系坐标），不再各用一套措辞；JSON 里仍存英文 key，
  编辑下拉框悬停可看 key，手输 key 或显示名都能识别，
  未知坐标系原样保留。
- 工具栏图标改单色：未激活灰色（#6d6d6d）、激活白色
  （#ffffff），与自带图标一致（实测系外行星/流星雨图标
  on 为纯白、off 为 109 灰）；悬停淡入淡出是 StelButton
  自带的光晕动画，本插件已按自带方式传入光晕图。

## 工具栏图标大小与所在宿列（0.3.2 已修复）

0.3.1 实测发现两处问题，0.3.2 修复：

- 工具栏图标只有针尖大：StelButton 把输入图标按 5 倍像素比
  处理（`GUI_INPUT_PIXMAPS_SCALE = 5`），自带插件按钮图都是
  160×160 PNG，逻辑大小 32px；本插件把 SVG 渲染成 32×32，
  显示出来只剩 6.4px。现渲染为 160×160，与相邻自带图标
  大小一致。
- 星表编辑表格的「所在宿」列只在入宿度/去极度
  （equatorial_cn）坐标系下显示，其他坐标系隐藏该列；
  隐藏只是不显示，条目数据里的所在宿字段原样保留。

## 界面风格与工具栏按钮（0.3.1 已修复）

0.3.0 实测发现四处与自带插件不一致，0.3.1 修复：

- 标题栏灰色：自带样式表 `normalStyle.css` 用 `QFrame#titleBar`
  选择器画渐变黑标题栏，靠 .ui 里的 `name="titleBar"` 命中；
  本插件代码创建的 TitleBar 没设 objectName，现已补上，对话框
  外边距也改为与自带插件一致的 0。
- 底部工具栏按钮看不见：静态插件必须调用
  `Q_INIT_RESOURCE(HistoricalStarCatalogs)` 注册 .qrc 资源（自带
  插件都在 `getPluginInfo()` 里做），此前漏了，按钮 SVG 图标
  未注册、渲染成透明图，按钮实际存在但不可见。现已补上。
- 星表列表灰底、编辑表格白底：全局样式表把 QTreeView 定为
  灰色、QTableView 未定义（平台默认白底），而自带插件列表是
  QListView 黑底。现把 QListView 的黑底浅字/金色选中配色套到
  本插件的星表树和编辑表格上。
- 编辑器新增条目只能加在末尾：现可在选中行前/后插入（见上）。

## 打开文件夹闪退（已修复）

旧版双击星表条目直接用系统默认程序打开 .json 文件：Windows 上
.json 若无关联或关联损坏，资源管理器会闪出窗口又立刻关闭，看
起来像闪退；「浏览」用的原生文件对话框在初始目录失效或 shell
扩展异常时也会一闪而退。修复：双击/「定位选中文件」改为在文件
管理器中定位文件（Windows 用 `explorer /select,`，其他平台打开
所在目录），新增「打开星表目录」按钮，所有打开操作都先检查路径
存在、失败时在状态栏提示；浏览/保存改用 Qt 自带文件对话框并从
星表目录（或主目录）打开。

## 弹出对话框空白（0.2.1 已修复）

0.2.0 在 Windows 上点击手动标星的颜色按钮、或「浏览」导入
坐标 JSON，弹出的窗口全白、无控件。原因相同：插件对话框控件
嵌在图形场景的 `QGraphicsProxyWidget` 里，顶层弹出对话框以它
为父窗口时会渲染空白；核心和自带插件（`ColorButton`、
Satellites、AstroCalc 等）一律把颜色/文件对话框挂在主窗口
（`StelMainView`）下。0.2.1 把颜色选择、浏览导入、保存 JSON
三个对话框都改为挂主窗口，并使用 Qt 自带对话框实现
（`DontUseNativeDialog`）。

## 数据位置

内置星表在 `data/starcatalog/`，安装到数据目录的
`modules/HistoricalStarCatalogs/starcatalog/`。运行时查找顺序：

1. 用户目录 `modules/HistoricalStarCatalogs/starcatalog/`
   （把自己的星表放这里可覆盖/补充内置数据）；
2. 安装目录 `modules/HistoricalStarCatalogs/starcatalog/`；
3. 可执行文件同目录的 `starcatalog/`（原分支的发行布局，兼容旧版）；
4. 源码树相对路径（开发构建）。

## 数据格式

星表文件是 JSON 数组，每个元素是一部星表：

```json
[
  {
    "id": "陈卓星表石氏旧测星",
    "epoch": "J-102.0",
    "use_epoch": true,
    "update_search_lists": false,
    "show_names": true,
    "coordinate_system": "equatorial_cn",
    "default_color": "00ffff",
    "data": [
      {"name": "摄提", "mansion": "角", "x": 8.25, "y": 59.5,
       "id_star": "η_Boo", "HIP": [67927], "note": ""}
    ]
  }
]
```

星表级字段（均可选，除 `data`）：

| 字段 | 含义 |
|---|---|
| `id` | 星表标识，显示在信息面板 |
| `epoch` / `use_epoch` | 历元（`Jxxxx.x`、`Bxxxx.x`、`JD...` 或纯 JD 数）；`use_epoch` 为 true 时加载会把模拟时间跳到该历元 |
| `show` | 是否绘制标识（默认 true；false 时只做导出等处理） |
| `show_names` | 是否显示名称标签（默认 true） |
| `update_search_lists` | 条目是否进入搜索列表（默认 false） |
| `coordinate_system` | 见上；缺省/未知时用对话框中的「回退坐标系」 |
| `default_icon` | `cross` / `circle` / `dot`（默认 cross） |
| `default_size` | 0–7 的整数（默认 6，数字越大标识越小） |
| `default_color` | `rrggbb` 十六进制颜色（默认绿色 `19ff19` 附近） |
| `degrees_per_circle` / `_x` / `_y` | `equatorial_cn` 的周天度数（默认 365.25） |
| `mansions` | 覆盖二十八宿距星：`[{"name": "角", "defining_star": 65474}]`（HIP 编号） |
| `export_data` / `export_URL` | 把换算后的坐标导出为 JSON；路径可为目录或 `.json` 文件，缺省为程序目录 `data/export.json`。注意：加载带此字段的星表会写文件，只加载可信数据 |

条目级字段：

| 字段 | 含义 |
|---|---|
| `name` | 星名，原样显示；空名条目不绘制 |
| `x` / `y` | 坐标。`equatorial_cn` 时为数字：x 入宿度、y 去极度；其他坐标系时为字符串，如 `"12h34m56s"`、`"+12°34'56\""`、`"123.45°"` |
| `mansion` | `equatorial_cn` 的所在宿（必填） |
| `io_degree` | 赤道内外度，与 y 二选一：y = 周天/4 − io_degree |
| `icon` / `size` / `color` | 覆盖星表默认标识样式；size 为 0–9，≥8.5 时强制为 dot，cross 且 size ≥7.5 时也转为 dot |
| `id_star` / `HIP` / `Gaia` / `note` | 证认信息，显示在信息面板；导出时用 HIP[0] 查证认星坐标写入 `id_ra`/`id_dec` |

`equatorial_cn` 的换算：以所在宿距星在当前模拟历元的赤经为起点，
赤经 = 距星赤经 + 入宿度 × 360°/周天度数；赤纬 = 90° −
去极度 × 360°/周天度数。因此加载这类星表前模拟时间应设在星表
历元（`use_epoch` 会自动跳转）。

内置数据共 27 个星表 JSON（外加 `_catalog_list.json` 与
`sort_catalog.py` 排序脚本，脚本仅作数据维护参考，插件不执行它），
含陈卓三家、景祐 1034、皇祐 1052、增广考异 1106、天文汇钞、
大统通占、七政推步、崇祯历书 1628、灵台仪象志 1672/1673、
仪象考成 1744–1844、日本天文琼统 1690、观津星表，以及西方星表
Hevelius、Flamsteed、Boss 1900（校准版）、GC 1937。

## 数据来源与署名

星表数据与可视化功能来自观津邀月（Kwantsin）的
`chinese-skyculture-enhancement` 分支，维护者 GitHub
<https://github.com/Guanjin0562>，知乎专栏「观星邀月」
<https://www.zhihu.com/column/c_1644824280952295424>。
各星表 JSON 内的 `json_author`、`source`、`data_description` 等
字段记录了该星表的制作者与文献来源（例如 GC 1937 的 `source`
字段注明 Benjamin Boss《General Catalogue of 33342 Stars for the
Epoch 1950》、VizieR I/113A，坐标已换算为 J2000/ICRS），使用时
请保留这些署名。插件代码与 Stellarium 一样遵循 GPL-2.0 或更高
版本；数据文件的许可沿用原分支的说明，本插件不另行声明。

## 与原分支实现的差异

- 入口从搜索对话框的页签改为独立对话框 + 工具栏按钮；搜索
  对话框恢复上游原样。
- 标识由插件自己的对象模块绘制，不再借用核心
  `CustomObjectMgr`/`CustomDataObject`；「清屏（星表）」只清除
  星表标识，星位标识单独清除。
- 标识图标原为分支新增的 `textures/cross0.png` 等纹理（上游
  没有），插件改用线条绘制十字/圆/点，大小映射公式不变，
  外观略有差别。工具栏按钮使用插件自己的 SVG 图标。
- 坐标系缺省时的回退：原实现用搜索对话框当前坐标系；插件有
  自己的「回退坐标系」设置，初始值取旧配置
  `search/coordinate_system`（缺省 `equatorialJ2000`）。
- 转换坐标时不再改动视角的 up 向量（原实现借用了搜索定位的
  代码路径）。
- `update_search_lists` 时原实现每加一颗星就刷新一次搜索列表，
  插件改为整部星表加载完刷新一次。
- 修复原实现导出时 HIP 数组为空/证认星未找到时读取未初始化
  坐标的问题；导出不再做写探针文件测试。
- cross 图标 size ≥7.5 转 dot 的规则原实现只在
  `equatorial_cn` 分支有，插件统一应用。
- 信息面板新增星表 id、宿、证认、HIP、备注显示（原实现只有
  名称/类型/坐标）。

## 已知限制

- 信息面板的入宿度/去极度、黄道入宿度/黄纬、星次显示不在本期
  范围：它们在原分支写在核心 `ConstellationMgr`/`StelObject`
  里，插件没有现成接口往信息面板插入，后续可做独立信息小窗。
- 星表交叉证认搜索（Piazzi/GC/Boss/BD 等编号互查）与
  CrossIdReview 插件不在本期范围。
- 东亚星空文化数据（`chinese_yixiang` 等）不在本插件内，仍在
  原分支。
- 加载大星表（如 GC 1937 的三万余条）为同步操作，界面会短暂
  无响应，与原实现相同。
