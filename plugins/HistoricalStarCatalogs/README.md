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

- 工具栏按钮（插件组）打开对话框；也可在配置窗口的插件页启用/配置。
- 星表列表按 `starcatalog/_catalog_list.json` 的 `files` 顺序显示
  （以 `#` 开头的条目按原实现因文件不存在而跳过）；没有该文件时
  按文件名列出目录中的 JSON。
- 多选批量加载、「清屏并加载选中文件」、「清屏」、全选/取消全选、
  更新列表；双击条目用系统程序打开对应 JSON。
- 导入任意坐标 JSON 文件（原「加载座标数据」）。
- 标识图标（cross/circle/dot）、颜色、大小、是否显示名称均可由
  JSON 自定义；名称原样显示，不翻译、不按空格拆分。
- 选中标识时信息面板显示星表 id、所在宿、证认（id_star）、HIP
  编号、备注及坐标。`update_search_lists: true` 的星表条目可通过
  搜索框按名查找。
- 支持的坐标系：`equatorialJ2000`、`equatorial`（含
  `equatorial_dms`）、`horizontal`、`galactic`、`supergalactic`、
  `ecliptic`、`eclipticJ2000`，以及中国传统赤道坐标
  `equatorial_cn`（入宿度/去极度）。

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
  `CustomObjectMgr`/`CustomDataObject`；「清屏」只清除本插件的
  标识，不再连带删除手工标识等其他自定义对象。
- 标识图标原为分支新增的 `textures/cross0.png` 等纹理（上游
  没有），插件改用线条绘制十字/圆/点，大小映射公式不变，
  外观略有差别。工具栏按钮暂用核心的星座标签图标。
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
