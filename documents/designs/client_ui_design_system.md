# MuzimiPlay 客户端设计系统（从现有界面提取）

提取来源：`client/MuzimiPlay/*.ui`（muzimiplayer / homepagewidget / myselfwidget / newpassworddialog / modifymyselfdialog / videobox / volume / playslider）的 styleSheet，配合离屏渲染截图核对。

## 色彩

| 角色 | 值 | 现有用例 |
| --- | --- | --- |
| 页面底色 | `#F7FBF1` | `MuzimiPlayerBg`、`#scrollArea`、`#videoScroll`、对话框根节点 |
| 面板/分区底色 | `#ECEFE6` | `#baseInfoArea`、`#titleLabel`（对话框标题条） |
| 主色（品牌绿） | `#4A7549` | `#submitBtn`/`#cancelBtn` 底色、`#myVideoLabel`、`#nicknameLabel`、统计数字 |
| 交互深绿 | `#3B6939` | volume / playslider 进度与 hover |
| 按下最深绿 | `#192C19` | volume / playslider 已加载段 |
| 浅薄荷强调 | `rgba(207,227,201,.2/.6)`（`#CFE3C9`） | `#tipLabel` 提示条、首页搜索按钮与悬浮按钮 |
| 输入框底色 | `#FFFFFF` | `#nicknameEdit`、`#passwordBtn` |
| 主文本 | `#222222`（标题条上用 `#191D17`） | 对话框标签、`#fileName` |
| 次文本 | `#424940` / `#666666` | `#phoneNumberLabel`、`#videoTitle` |
| 弱化文本 | `#999999` | 统计标签、`#quitBtn`、占位提示 |
| 边框/分割线 | `#DDDDDD` | 输入框描边、对话框外框、退出按钮 |
| 滚动条手柄 | `#E8E8E8` | 各 QScrollArea |
| 功能色·错误/必填 | `red` | `#messageLabel` |

## 字体与字号

- 字体：微软雅黑（首页分类导航用 MiSans Medium / Demibold）
- 正文 16px，区块标题与文件名 18px，对话框正文 14px，提示 12px
- 字重：标题条与文件名为 bold，其余常规

## 圆角

2px 单行输入 → 4px 按钮/多行输入/下拉 → 13~15px 胶囊按钮 → 16px 圆形图标按钮 → 30px 头像 → 5px 滚动条手柄（`min-height:134px`）

## 组件范式

- **主按钮**：`background:#4A7549; color:#FFFFFF; border:none; border-radius:4px`，hover `#3B6939`，pressed `#192C19`
- **输入容器**：`background:#FFFFFF; border:1px solid #DDDDDD; border-radius:2px`，内部控件 `border:none`
- **滚动区**：`#scrollArea{border:none;background:#F7FBF1}` + 10px 轨道、5px 圆角 `#E8E8E8` 手柄、隐藏上下箭头
- **图标按钮**：`border:none;background:transparent;border-image:url(:/images/...)`
- **状态反馈**：图标按钮 hover `#E0E0E0`、pressed `#D0D0D0`

## 上传页配色重构映射

| 控件 | 课件原值 | 现值 | 依据 |
| --- | --- | --- | --- |
| pageBg | `#FFFFFF` | `#F7FBF1` | 全站页面底色 |
| uploadWidget | `#F5F5F5` | `#ECEFE6` | 与"我的"页顶部信息条一致 |
| scrollArea 轨道 | `#FFFFFF` | `#F7FBF1`（手柄补 `min-height:134px`） | 与"我的"/首页滚动条一致 |
| myVideo | `#000000` | `#4A7549` | 对应 `#myVideoLabel` |
| uploadProgress | `#222222` | `#4A7549` | 进行态用主色 |
| star / titleStar | `#FF006F` | `red` | 项目既有功能色 |
| titleContentBox / plainTextEdit / kinds 描边 | `#DFE1E6` | `#DDDDDD` + `#FFFFFF` 底 | 输入框范式 |
| seperatorLine | `#DFE1E6` | `#DDDDDD` | 分割线 |
| commitBtn | `#3ECEFE` | `#4A7549`（hover `#3B6939`、pressed `#192C19`） | 主按钮范式 |
| changeButton | 透明底白字 | 保留，新增 hover 半透明黑遮罩 | 叠在封面上的按钮 |
| 各表单标签 | 未设色 | `QLabel{color:#222222}` 统一 | 对话框标签约定 |

未改动：`folder`、`downIcon`、`imageLabel`、`kinds` 下拉箭头为位图资源（`wenjian.png`/`wancheng.png`/`fengmian.png`/`xiala.png`），其中蓝色文件夹与蓝色对勾图标与新绿色系略有出入，需换图才能完全统一。
