/*
 * Historical Star Catalogs plug-in for Stellarium
 *
 * Copyright (C) 2026 Kwantsin (观津邀月) and contributors
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "HistoricalStarCatalogsDialog.hpp"
#include "HistoricalStarCatalogs.hpp"

#include "Dialog.hpp"
#include "StelApp.hpp"
#include "StelMainView.hpp"
#include "StelTranslator.hpp"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QProcess>
#include <QPushButton>
#include <QSpinBox>
#include <QStringListModel>
#include <QTabWidget>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

HistoricalStarCatalogsDialog::HistoricalStarCatalogsDialog(HistoricalStarCatalogs* plugin_)
	: StelDialog("HistoricalStarCatalogsDialog")
	, plugin(plugin_)
	, catalogModel(Q_NULLPTR)
	, catalogListView(Q_NULLPTR)
	, coordinateFileEdit(Q_NULLPTR)
	, fallbackSystemCombo(Q_NULLPTR)
	, directoryLabel(Q_NULLPTR)
	, manualNameEdit(Q_NULLPTR)
	, manualSystemCombo(Q_NULLPTR)
	, manualXLabel(Q_NULLPTR)
	, manualYLabel(Q_NULLPTR)
	, manualXEdit(Q_NULLPTR)
	, manualYEdit(Q_NULLPTR)
	, manualMansionCombo(Q_NULLPTR)
	, manualUseEpochCheck(Q_NULLPTR)
	, manualEpochSpin(Q_NULLPTR)
	, manualIconCombo(Q_NULLPTR)
	, manualColorButton(Q_NULLPTR)
	, manualColor(0x19, 0xff, 0x19)
	, manualSizeSpin(Q_NULLPTR)
	, manualShowNameCheck(Q_NULLPTR)
	, manualNoteEdit(Q_NULLPTR)
	, pickButton(Q_NULLPTR)
	, manualListWidget(Q_NULLPTR)
	, statusLabel(Q_NULLPTR)
{
}

HistoricalStarCatalogsDialog::~HistoricalStarCatalogsDialog()
{
}

void HistoricalStarCatalogsDialog::retranslate()
{
	// Labels are set in createDialogContent(); catalogue and marker names
	// are data and are never translated.
}

void HistoricalStarCatalogsDialog::createDialogContent()
{
	QVBoxLayout* mainLayout = new QVBoxLayout(dialog);
	mainLayout->setContentsMargins(6, 6, 6, 6);
	mainLayout->setSpacing(6);

	TitleBar* titleBar = new TitleBar(dialog);
	titleBar->setTitle(q_("Historical Star Catalogs"));
	mainLayout->addWidget(titleBar);
	connect(titleBar, &TitleBar::closeClicked, this, &StelDialog::close);
	connect(titleBar, &TitleBar::movedTo, this, &StelDialog::handleMovedTo);

	// Tab layout as in the bundled plug-ins (Satellites, Exoplanets, ...).
	QTabWidget* tabs = new QTabWidget(dialog);
	tabs->addTab(createCatalogTab(), QStringLiteral("星表"));
	tabs->addTab(createManualTab(), QStringLiteral("手工标识"));
	tabs->addTab(createAboutTab(), q_("About"));
	mainLayout->addWidget(tabs, 1);

	statusLabel = new QLabel(dialog);
	statusLabel->setWordWrap(true);
	mainLayout->addWidget(statusLabel);
	connect(plugin, &HistoricalStarCatalogs::markersChanged,
	        this, &HistoricalStarCatalogsDialog::setStatus);
	connect(plugin, &HistoricalStarCatalogs::manualMarkersChanged,
	        this, &HistoricalStarCatalogsDialog::refreshManualList);
	connect(plugin, &HistoricalStarCatalogs::skyPositionPicked,
	        this, &HistoricalStarCatalogsDialog::onSkyPositionPicked);
	connect(plugin, &HistoricalStarCatalogs::pickModeChanged, this,
	        [this](bool active){
		        if (pickButton)
		        {
			        pickButton->setChecked(active);
			        pickButton->setText(active ? QStringLiteral("点选中…（右键/Esc 取消）")
			                                   : QStringLiteral("在天空中点选添加"));
		        }
	        });

	refreshCatalogList();
	refreshManualList();
	setStatus(q_("%1 catalogue markers, %2 manual markers plotted.")
	          .arg(plugin->catalogMarkerCount()).arg(plugin->manualMarkerCount()));
}

QWidget* HistoricalStarCatalogsDialog::createCatalogTab()
{
	QWidget* tab = new QWidget(dialog);
	QVBoxLayout* layout = new QVBoxLayout(tab);
	layout->setContentsMargins(6, 6, 6, 6);
	layout->setSpacing(6);

	QHBoxLayout* directoryLayout = new QHBoxLayout();
	directoryLabel = new QLabel(tab);
	directoryLabel->setWordWrap(true);
	QPushButton* openDirectoryButton = new QPushButton(QStringLiteral("打开星表目录"), tab);
	directoryLayout->addWidget(directoryLabel, 1);
	directoryLayout->addWidget(openDirectoryButton);
	layout->addLayout(directoryLayout);
	connect(openDirectoryButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::openCatalogDirectory);

	catalogModel = new QStringListModel(this);
	catalogListView = new QListView(tab);
	catalogListView->setModel(catalogModel);
	catalogListView->setSelectionMode(QAbstractItemView::ExtendedSelection);
	catalogListView->setSelectionBehavior(QAbstractItemView::SelectItems);
	catalogListView->setToolTip(QStringLiteral("双击条目在文件管理器中定位对应 JSON"));
	layout->addWidget(catalogListView, 1);
	connect(catalogListView, &QListView::doubleClicked,
	        this, &HistoricalStarCatalogsDialog::openCatalogFile);

	QHBoxLayout* selectionLayout = new QHBoxLayout();
	QPushButton* selectAllButton = new QPushButton(q_("Select all"), tab);
	QPushButton* deselectAllButton = new QPushButton(q_("Deselect all"), tab);
	QPushButton* refreshButton = new QPushButton(q_("Refresh list"), tab);
	QPushButton* openFileButton = new QPushButton(QStringLiteral("定位选中文件"), tab);
	selectionLayout->addWidget(selectAllButton);
	selectionLayout->addWidget(deselectAllButton);
	selectionLayout->addWidget(refreshButton);
	selectionLayout->addWidget(openFileButton);
	layout->addLayout(selectionLayout);
	connect(selectAllButton, &QPushButton::clicked, catalogListView, &QListView::selectAll);
	connect(deselectAllButton, &QPushButton::clicked, catalogListView, &QListView::clearSelection);
	connect(refreshButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::refreshCatalogList);
	connect(openFileButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::openSelectedCatalogFile);

	QHBoxLayout* loadLayout = new QHBoxLayout();
	QPushButton* clearButton = new QPushButton(QStringLiteral("清屏（星表）"), tab);
	clearButton->setToolTip(QStringLiteral("只清除星表标识，手工标识保留"));
	QPushButton* loadClearButton = new QPushButton(QStringLiteral("清屏并加载选中文件"), tab);
	QPushButton* loadButton = new QPushButton(QStringLiteral("加载选中文件"), tab);
	loadLayout->addWidget(clearButton);
	loadLayout->addWidget(loadClearButton);
	loadLayout->addWidget(loadButton);
	layout->addLayout(loadLayout);
	connect(clearButton, &QPushButton::clicked, plugin, &HistoricalStarCatalogs::clearMarkers);
	connect(loadClearButton, &QPushButton::clicked, this, [this](){ loadSelected(true); });
	connect(loadButton, &QPushButton::clicked, this, [this](){ loadSelected(false); });

	QGroupBox* importGroup = new QGroupBox(QStringLiteral("导入坐标 JSON"), tab);
	QVBoxLayout* importGroupLayout = new QVBoxLayout(importGroup);
	QHBoxLayout* importLayout = new QHBoxLayout();
	coordinateFileEdit = new QLineEdit(importGroup);
	coordinateFileEdit->setPlaceholderText(q_("Coordinate data file (.json)"));
	QPushButton* browseButton = new QPushButton(q_("Browse..."), importGroup);
	QPushButton* importButton = new QPushButton(QStringLiteral("加载座标数据"), importGroup);
	importLayout->addWidget(coordinateFileEdit, 1);
	importLayout->addWidget(browseButton);
	importLayout->addWidget(importButton);
	importGroupLayout->addLayout(importLayout);
	layout->addWidget(importGroup);
	connect(browseButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::browseCoordinateFile);
	connect(importButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::importCoordinateFile);

	QHBoxLayout* fallbackLayout = new QHBoxLayout();
	fallbackLayout->addWidget(new QLabel(q_("Fallback coordinate system:"), tab));
	fallbackSystemCombo = new QComboBox(tab);
	fallbackSystemCombo->addItem(qc_("Equatorial (J2000.0)", "coordinate system"), "equatorialJ2000");
	fallbackSystemCombo->addItem(qc_("Equatorial", "coordinate system"), "equatorial");
	fallbackSystemCombo->addItem(qc_("Horizontal", "coordinate system"), "horizontal");
	fallbackSystemCombo->addItem(qc_("Galactic", "coordinate system"), "galactic");
	fallbackSystemCombo->addItem(qc_("Supergalactic", "coordinate system"), "supergalactic");
	fallbackSystemCombo->addItem(qc_("Ecliptic", "coordinate system"), "ecliptic");
	fallbackSystemCombo->addItem(qc_("Ecliptic (J2000.0)", "coordinate system"), "eclipticJ2000");
	const int fallbackIndex = fallbackSystemCombo->findData(plugin->fallbackCoordinateSystem());
	if (fallbackIndex >= 0)
		fallbackSystemCombo->setCurrentIndex(fallbackIndex);
	fallbackLayout->addWidget(fallbackSystemCombo, 1);
	layout->addLayout(fallbackLayout);
	connect(fallbackSystemCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
	        [this](int index){
		        plugin->setFallbackCoordinateSystem(fallbackSystemCombo->itemData(index).toString());
	        });

	return tab;
}

QWidget* HistoricalStarCatalogsDialog::createManualTab()
{
	QWidget* tab = new QWidget(dialog);
	QVBoxLayout* layout = new QVBoxLayout(tab);
	layout->setContentsMargins(6, 6, 6, 6);
	layout->setSpacing(6);

	QGroupBox* formGroup = new QGroupBox(QStringLiteral("添加手工标识"), tab);
	QFormLayout* form = new QFormLayout(formGroup);

	manualNameEdit = new QLineEdit(formGroup);
	manualNameEdit->setPlaceholderText(QStringLiteral("古代星名 / 民间星名"));
	form->addRow(QStringLiteral("星名:"), manualNameEdit);

	manualSystemCombo = new QComboBox(formGroup);
	manualSystemCombo->addItem(QStringLiteral("赤道坐标 (J2000)"), "equatorialJ2000");
	manualSystemCombo->addItem(QStringLiteral("赤道坐标（指定年份）"), "equatorial");
	manualSystemCombo->addItem(QStringLiteral("黄道坐标 (J2000)"), "eclipticJ2000");
	manualSystemCombo->addItem(QStringLiteral("黄道坐标（指定年份）"), "ecliptic");
	manualSystemCombo->addItem(QStringLiteral("入宿度 / 去极度"), "equatorial_cn");
	form->addRow(QStringLiteral("坐标系:"), manualSystemCombo);

	manualMansionCombo = new QComboBox(formGroup);
	manualMansionCombo->addItems(HistoricalStarCatalogs::mansionNames());
	form->addRow(QStringLiteral("所在宿:"), manualMansionCombo);

	manualXLabel = new QLabel(QStringLiteral("赤经:"), formGroup);
	manualXEdit = new QLineEdit(formGroup);
	form->addRow(manualXLabel, manualXEdit);
	manualYLabel = new QLabel(QStringLiteral("赤纬:"), formGroup);
	manualYEdit = new QLineEdit(formGroup);
	form->addRow(manualYLabel, manualYEdit);

	QHBoxLayout* epochLayout = new QHBoxLayout();
	manualUseEpochCheck = new QCheckBox(QStringLiteral("按年份换算"), formGroup);
	manualEpochSpin = new QDoubleSpinBox(formGroup);
	manualEpochSpin->setRange(-4712.0, 9999.0);
	manualEpochSpin->setDecimals(1);
	manualEpochSpin->setValue(2000.0);
	manualEpochSpin->setSuffix(QStringLiteral(" 年"));
	epochLayout->addWidget(manualUseEpochCheck);
	epochLayout->addWidget(manualEpochSpin, 1);
	form->addRow(QStringLiteral("坐标年份:"), epochLayout);

	QHBoxLayout* styleLayout = new QHBoxLayout();
	manualIconCombo = new QComboBox(formGroup);
	manualIconCombo->addItem(QStringLiteral("十字"), "cross");
	manualIconCombo->addItem(QStringLiteral("圆圈"), "circle");
	manualIconCombo->addItem(QStringLiteral("圆点"), "dot");
	manualColorButton = new QPushButton(formGroup);
	manualColorButton->setMinimumWidth(64);
	manualSizeSpin = new QSpinBox(formGroup);
	manualSizeSpin->setRange(0, 7);
	manualSizeSpin->setValue(4);
	manualSizeSpin->setToolTip(QStringLiteral("0–7，数字越大标识越小"));
	manualShowNameCheck = new QCheckBox(QStringLiteral("显示星名"), formGroup);
	manualShowNameCheck->setChecked(true);
	styleLayout->addWidget(manualIconCombo);
	styleLayout->addWidget(manualColorButton);
	styleLayout->addWidget(new QLabel(QStringLiteral("大小:"), formGroup));
	styleLayout->addWidget(manualSizeSpin);
	styleLayout->addWidget(manualShowNameCheck);
	styleLayout->addStretch(1);
	form->addRow(QStringLiteral("形状/颜色:"), styleLayout);

	manualNoteEdit = new QLineEdit(formGroup);
	manualNoteEdit->setPlaceholderText(QStringLiteral("可选，显示在信息面板"));
	form->addRow(QStringLiteral("备注:"), manualNoteEdit);

	layout->addWidget(formGroup);

	QHBoxLayout* addLayout = new QHBoxLayout();
	QPushButton* addButton = new QPushButton(QStringLiteral("添加标识"), tab);
	pickButton = new QPushButton(QStringLiteral("在天空中点选添加"), tab);
	pickButton->setCheckable(true);
	pickButton->setToolTip(QStringLiteral("点选模式下在天空中点击添加，右键或 Esc 取消"));
	addLayout->addWidget(addButton);
	addLayout->addWidget(pickButton);
	layout->addLayout(addLayout);
	connect(addButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::addManualMarker);
	connect(pickButton, &QPushButton::toggled,
	        this, &HistoricalStarCatalogsDialog::togglePickMode);
	connect(manualColorButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::chooseColor);
	connect(manualSystemCombo, qOverload<int>(&QComboBox::currentIndexChanged),
	        this, &HistoricalStarCatalogsDialog::updateCoordinateLabels);

	QGroupBox* listGroup = new QGroupBox(QStringLiteral("已添加的手工标识"), tab);
	QVBoxLayout* listLayout = new QVBoxLayout(listGroup);
	manualListWidget = new QListWidget(listGroup);
	listLayout->addWidget(manualListWidget, 1);
	QHBoxLayout* listButtonLayout = new QHBoxLayout();
	QPushButton* deleteButton = new QPushButton(QStringLiteral("删除选中"), listGroup);
	QPushButton* deleteSkyButton = new QPushButton(QStringLiteral("删除天空中选中的"), listGroup);
	QPushButton* clearManualButton = new QPushButton(QStringLiteral("清除全部手工标识"), listGroup);
	QPushButton* saveButton = new QPushButton(QStringLiteral("保存为 JSON..."), listGroup);
	listButtonLayout->addWidget(deleteButton);
	listButtonLayout->addWidget(deleteSkyButton);
	listButtonLayout->addWidget(clearManualButton);
	listButtonLayout->addWidget(saveButton);
	listLayout->addLayout(listButtonLayout);
	layout->addWidget(listGroup, 1);
	connect(deleteButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::deleteSelectedManualMarker);
	connect(deleteSkyButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::deleteSkySelectedManualMarker);
	connect(clearManualButton, &QPushButton::clicked,
	        plugin, &HistoricalStarCatalogs::clearManualMarkers);
	connect(saveButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::saveManualMarkers);

	updateCoordinateLabels();
	updateColorButton();
	return tab;
}

QWidget* HistoricalStarCatalogsDialog::createAboutTab()
{
	QWidget* tab = new QWidget(dialog);
	QVBoxLayout* layout = new QVBoxLayout(tab);
	layout->setContentsMargins(6, 6, 6, 6);
	layout->setSpacing(6);

	QTextBrowser* browser = new QTextBrowser(tab);
	browser->setOpenExternalLinks(true);
	browser->setHtml(QStringLiteral(
		"<h2>Historical Star Catalogs（古星表）</h2>"
		"<p>版本 %1</p>"
		"<p>把 JSON 星表（中国古代星表、西方历史星表）加载为天球上的"
		"标识与名称标签，用于研究中西方古代恒星观测数据；支持赤道、"
		"黄道、银道等坐标系，以及中国传统赤道坐标（入宿度/去极度）。"
		"也可以手工添加单个标识（输入坐标或在天空中点选），标注古代"
		"星名/民间星名，并保存为 JSON。</p>"
		"<h3>数据来源与署名</h3>"
		"<p>星表数据与可视化功能来自观津邀月（Kwantsin）的 "
		"chinese-skyculture-enhancement 分支，维护者 GitHub："
		"<a href=\"https://github.com/Guanjin0562\">github.com/Guanjin0562</a>，"
		"知乎专栏「观星邀月」："
		"<a href=\"https://www.zhihu.com/column/c_1644824280952295424\">"
		"zhihu.com/column/c_1644824280952295424</a>。"
		"各星表 JSON 内的 json_author、source、data_description 等字段"
		"记录了该星表的制作者与文献来源，使用时请保留这些署名；"
		"数据文件的许可沿用原分支的说明，本插件不另行声明。</p>"
		"<h3>许可证</h3>"
		"<p>插件代码与 Stellarium 一样遵循 GNU GPL 第 2 版或更高版本"
		"（GPL-2.0-or-later）。</p>"
		"<p>作者：Kwantsin（观津邀月）及贡献者。</p>")
		.arg(QStringLiteral(HISTORICALSTARCATALOGS_PLUGIN_VERSION)));
	layout->addWidget(browser, 1);
	return tab;
}

void HistoricalStarCatalogsDialog::refreshCatalogList()
{
	if (!catalogModel)
		return;
	catalogModel->setStringList(plugin->catalogFiles());
	catalogListView->clearSelection();

	const QString dir = plugin->catalogDirectory();
	if (dir.isEmpty())
		directoryLabel->setText(q_("No starcatalog directory found. Put catalogues into "
		                            "modules/HistoricalStarCatalogs/starcatalog in the user directory."));
	else
		directoryLabel->setText(q_("Catalogue directory: %1").arg(dir));
}

void HistoricalStarCatalogsDialog::loadSelected(bool clearFirst)
{
	if (clearFirst)
		plugin->clearMarkers();

	const QModelIndexList selected = catalogListView->selectionModel()->selectedIndexes();
	if (selected.isEmpty())
	{
		setStatus(q_("No catalogue selected."));
		return;
	}
	for (const QModelIndex& index : selected)
	{
		const QString filePath = plugin->resolveCatalogFile(index.data().toString());
		if (filePath.isEmpty())
			setStatus(q_("File not found: %1").arg(index.data().toString()));
		else
			plugin->loadCatalogFile(filePath);
	}
}

void HistoricalStarCatalogsDialog::browseCoordinateFile()
{
	// Parent the dialog to the main view, not to this dialog widget:
	// the widget lives inside a QGraphicsProxyWidget, and a top-level
	// dialog parented to it opens blank on Windows (same for the colour
	// and save dialogs).  Core dialogs all parent to StelMainView.
	// Also use Qt's own file dialog instead of the native one, whose
	// Windows shell version can flash open and immediately close.
	// Start in the catalogue directory when it exists so the dialog
	// never opens on a stale path.
	QString startDir = plugin->catalogDirectory();
	if (startDir.isEmpty() || !QDir(startDir).exists())
		startDir = QDir::homePath();
	QFileDialog fileDialog(&StelMainView::getInstance(), q_("Select coordinate data file"), startDir,
	                       q_("JSON files (*.json)"));
	fileDialog.setFileMode(QFileDialog::ExistingFile);
	fileDialog.setOption(QFileDialog::DontUseNativeDialog, true);
	if (fileDialog.exec() == QDialog::Accepted && !fileDialog.selectedFiles().isEmpty())
		coordinateFileEdit->setText(fileDialog.selectedFiles().first());
}

void HistoricalStarCatalogsDialog::importCoordinateFile()
{
	const QString filePath = coordinateFileEdit->text().trimmed();
	if (filePath.isEmpty())
	{
		setStatus(q_("No coordinate data file given."));
		return;
	}
	if (!QFileInfo::exists(filePath))
	{
		setStatus(q_("File not found: %1").arg(filePath));
		return;
	}
	plugin->loadCatalogFile(filePath);
	refreshCatalogList();
}

void HistoricalStarCatalogsDialog::openCatalogDirectory()
{
	const QString dir = plugin->catalogDirectory();
	if (dir.isEmpty() || !QDir(dir).exists())
	{
		setStatus(QStringLiteral("找不到星表目录，请先确认数据目录存在。"));
		return;
	}
	if (!QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))
		setStatus(QStringLiteral("无法打开星表目录: %1").arg(dir));
}

void HistoricalStarCatalogsDialog::openSelectedCatalogFile()
{
	const QModelIndexList selected = catalogListView->selectionModel()->selectedIndexes();
	if (selected.isEmpty())
	{
		setStatus(q_("No catalogue selected."));
		return;
	}
	openCatalogFile(selected.first());
}

void HistoricalStarCatalogsDialog::openCatalogFile(const QModelIndex& index)
{
	const QString filePath = plugin->resolveCatalogFile(index.data().toString());
	if (filePath.isEmpty() || !QFileInfo::exists(filePath))
	{
		setStatus(q_("File not found: %1").arg(index.data().toString()));
		return;
	}
	// Do not open the .json itself: on Windows it may have no (or a
	// broken) file association, so the shell flashes a window and
	// closes it again, which looks like a crash.  Reveal the file in
	// the file manager instead, and report failures in the status line.
#ifdef Q_OS_WIN
	const QString nativePath = QDir::toNativeSeparators(QFileInfo(filePath).absoluteFilePath());
	if (QProcess::startDetached(QStringLiteral("explorer.exe"),
	                            {QStringLiteral("/select,") + nativePath}))
		return;
#endif
	const QString dir = QFileInfo(filePath).absolutePath();
	if (!QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))
		setStatus(QStringLiteral("无法打开目录: %1").arg(dir));
	else
		setStatus(QStringLiteral("已打开目录，文件: %1").arg(QFileInfo(filePath).fileName()));
}

void HistoricalStarCatalogsDialog::updateCoordinateLabels()
{
	if (!manualSystemCombo)
		return;
	const QString system = manualSystemCombo->currentData().toString();
	const bool cn = (system == QStringLiteral("equatorial_cn"));
	const bool ecliptic = system.startsWith(QStringLiteral("ecliptic"));
	manualMansionCombo->setEnabled(cn);
	if (cn)
	{
		manualXLabel->setText(QStringLiteral("入宿度:"));
		manualYLabel->setText(QStringLiteral("去极度:"));
		manualXEdit->setPlaceholderText(QStringLiteral("如 8.25（周天 365.25 度）"));
		manualYEdit->setPlaceholderText(QStringLiteral("如 59.5"));
	}
	else if (ecliptic)
	{
		manualXLabel->setText(QStringLiteral("黄经:"));
		manualYLabel->setText(QStringLiteral("黄纬:"));
		manualXEdit->setPlaceholderText(QStringLiteral("如 123.45°"));
		manualYEdit->setPlaceholderText(QStringLiteral("如 +12°34'56\""));
	}
	else
	{
		manualXLabel->setText(QStringLiteral("赤经:"));
		manualYLabel->setText(QStringLiteral("赤纬:"));
		manualXEdit->setPlaceholderText(QStringLiteral("如 12h34m56s 或 123.45°"));
		manualYEdit->setPlaceholderText(QStringLiteral("如 +12°34'56\" 或 -12.5°"));
	}
	const bool epochSystem = (system == QStringLiteral("equatorial")
	                          || system == QStringLiteral("ecliptic") || cn);
	manualUseEpochCheck->setEnabled(epochSystem);
	manualEpochSpin->setEnabled(epochSystem);
	if (epochSystem && !manualUseEpochCheck->isChecked())
		manualUseEpochCheck->setChecked(true);
}

void HistoricalStarCatalogsDialog::updateColorButton()
{
	if (!manualColorButton)
		return;
	manualColorButton->setText(manualColor.name());
	manualColorButton->setStyleSheet(
		QStringLiteral("background-color: %1; color: %2;")
		.arg(manualColor.name(),
		     manualColor.lightness() > 128 ? QStringLiteral("black") : QStringLiteral("white")));
}

void HistoricalStarCatalogsDialog::chooseColor()
{
	// The plug-in dialog widget lives inside a QGraphicsProxyWidget, so it
	// must not parent a native dialog: on Windows the native colour dialog
	// then opens as a blank window. Parent it to the main view instead,
	// like core ColorButton and the Satellites plug-in do, and use Qt's own
	// dialog implementation (same fix as the file dialogs above).
	QColorDialog colorDialog(manualColor, &StelMainView::getInstance());
	colorDialog.setWindowTitle(QStringLiteral("选择标识颜色"));
	colorDialog.setOption(QColorDialog::DontUseNativeDialog, true);
	if (colorDialog.exec() == QDialog::Accepted)
	{
		const QColor color = colorDialog.selectedColor();
		if (color.isValid())
		{
			manualColor = color;
			updateColorButton();
		}
	}
}

ManualMarkerSpec HistoricalStarCatalogsDialog::manualSpecFromForm() const
{
	ManualMarkerSpec spec;
	spec.name = manualNameEdit->text();
	spec.coordinateSystem = manualSystemCombo->currentData().toString();
	spec.x = manualXEdit->text();
	spec.y = manualYEdit->text();
	spec.mansion = manualMansionCombo->currentText();
	spec.epochYear = manualEpochSpin->value();
	spec.useEpoch = manualUseEpochCheck->isChecked()
		&& (spec.coordinateSystem == QStringLiteral("equatorial")
		    || spec.coordinateSystem == QStringLiteral("ecliptic")
		    || spec.coordinateSystem == QStringLiteral("equatorial_cn"));
	spec.icon = manualIconCombo->currentData().toString();
	spec.color = manualColor.name().mid(1); // rrggbb, as in catalogue JSON
	spec.size = manualSizeSpin->value();
	spec.showName = manualShowNameCheck->isChecked();
	spec.note = manualNoteEdit->text();
	return spec;
}

void HistoricalStarCatalogsDialog::addManualMarker()
{
	QString error;
	if (!plugin->addManualMarker(manualSpecFromForm(), &error))
		setStatus(error);
}

void HistoricalStarCatalogsDialog::togglePickMode(bool active)
{
	if (active && manualNameEdit->text().trimmed().isEmpty())
	{
		setStatus(QStringLiteral("请先填写星名，再点选添加。"));
		pickButton->setChecked(false);
		return;
	}
	plugin->setPickMode(active);
}

void HistoricalStarCatalogsDialog::onSkyPositionPicked(const Vec3d& posJ2000)
{
	QString error;
	if (!plugin->addManualMarkerAtJ2000(manualSpecFromForm(), posJ2000, &error))
		setStatus(error);
}

void HistoricalStarCatalogsDialog::refreshManualList()
{
	if (!manualListWidget)
		return;
	manualListWidget->clear();
	manualListWidget->addItems(plugin->manualMarkerDescriptions());
}

void HistoricalStarCatalogsDialog::deleteSelectedManualMarker()
{
	const int row = manualListWidget->currentRow();
	if (row < 0)
	{
		setStatus(QStringLiteral("请先在列表中选中一个手工标识。"));
		return;
	}
	plugin->removeManualMarker(row);
}

void HistoricalStarCatalogsDialog::deleteSkySelectedManualMarker()
{
	if (!plugin->removeSelectedManualMarker())
		setStatus(QStringLiteral("天空中当前选中的不是手工标识。"));
}

void HistoricalStarCatalogsDialog::saveManualMarkers()
{
	if (plugin->manualMarkerCount() == 0)
	{
		setStatus(QStringLiteral("还没有手工标识可保存。"));
		return;
	}
	QString startDir = plugin->catalogDirectory();
	if (startDir.isEmpty() || !QDir(startDir).exists())
		startDir = QDir::homePath();
	QFileDialog fileDialog(&StelMainView::getInstance(), QStringLiteral("保存手工标识 JSON"),
	                       QDir(startDir).filePath(QStringLiteral("手工标识.json")),
	                       q_("JSON files (*.json)"));
	fileDialog.setAcceptMode(QFileDialog::AcceptSave);
	fileDialog.setDefaultSuffix(QStringLiteral("json"));
	fileDialog.setOption(QFileDialog::DontUseNativeDialog, true);
	if (fileDialog.exec() != QDialog::Accepted || fileDialog.selectedFiles().isEmpty())
		return;
	QString filePath = fileDialog.selectedFiles().first();
	if (!filePath.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive))
		filePath += QStringLiteral(".json");
	QString error;
	if (plugin->saveManualMarkers(filePath, &error))
		setStatus(QStringLiteral("已保存 %1 个手工标识到 %2，可用「导入坐标 JSON」重新加载。")
		          .arg(plugin->manualMarkerCount()).arg(filePath));
	else
		setStatus(error);
}

void HistoricalStarCatalogsDialog::setStatus(const QString& status)
{
	if (statusLabel)
		statusLabel->setText(status);
}
