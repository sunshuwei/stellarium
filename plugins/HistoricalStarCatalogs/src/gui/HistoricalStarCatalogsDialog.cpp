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
#include <QAbstractTableModel>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableView>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace
{

//! The single source of coordinate-system display names and axis
//! titles for the whole dialog.  The catalogue editor, the manual
//! marker page and the fallback-system combo all build their items
//! from this table, so the wording cannot fork between pages again
//! (0.3.2 had raw keys in the editor, Chinese names for manual
//! markers and English names for the fallback system).
struct CoordinateSystemInfo
{
	const char* key;         //!< value stored in JSON coordinate_system
	const char* displayName; //!< name shown in every combo box
	const char* xTitle;      //!< editor table header / manual x label
	const char* yTitle;      //!< editor table header / manual y label
};
const QVector<CoordinateSystemInfo>& coordinateSystems()
{
	static const QVector<CoordinateSystemInfo> systems = {
		{"equatorialJ2000", "赤道坐标 (J2000)", "赤经", "赤纬"},
		{"equatorial", "赤道坐标（指定年份）", "赤经", "赤纬"},
		{"equatorial_dms", "赤道坐标（度分秒）", "赤经", "赤纬"},
		{"eclipticJ2000", "黄道坐标 (J2000)", "黄经", "黄纬"},
		{"ecliptic", "黄道坐标（指定年份）", "黄经", "黄纬"},
		{"equatorial_cn", "入宿度 / 去极度", "入宿度", "去极度"},
		{"horizontal", "地平坐标", "方位角", "高度角"},
		{"galactic", "银道坐标", "银经", "银纬"},
		{"supergalactic", "超星系坐标", "超星系经度", "超星系纬度"},
	};
	return systems;
}
//! Look up by JSON key or by display name (the editor combo is
//! editable, so the user may type either); nullptr when unknown.
const CoordinateSystemInfo* coordinateSystemInfo(const QString& keyOrName)
{
	for (const CoordinateSystemInfo& info : coordinateSystems())
	{
		if (keyOrName == QLatin1String(info.key)
		    || keyOrName == QString::fromUtf8(info.displayName))
			return &info;
	}
	return nullptr;
}
//! Fill a combo from the shared table, optionally restricted to the
//! given keys (in table order).  The JSON key rides in item data and
//! is also the item tooltip, so the stored value stays discoverable.
void fillCoordinateSystemCombo(QComboBox* combo, const QStringList& keys = QStringList())
{
	for (const CoordinateSystemInfo& info : coordinateSystems())
	{
		if (!keys.isEmpty() && !keys.contains(QLatin1String(info.key)))
			continue;
		combo->addItem(QString::fromUtf8(info.displayName),
		               QString::fromLatin1(info.key));
		combo->setItemData(combo->count() - 1,
		                   QString::fromLatin1(info.key), Qt::ToolTipRole);
	}
}

//! Table model over the entry array of one catalogue.  Cells are
//! produced on demand, so even a catalogue with tens of thousands of
//! entries (e.g. GC1937) only renders the visible rows; searching goes
//! through a QSortFilterProxyModel.  Unknown entry fields are kept in
//! the underlying QJsonObject and written back unchanged.
class CatalogEntryModel : public QAbstractTableModel
{
public:
	struct Column { const char* key; const char* title; };
	static const QVector<Column>& columns()
	{
		static const QVector<Column> cols = {
			{"name", "星名"}, {"mansion", "所在宿"}, {"x", "赤经"},
			{"y", "赤纬"}, {"icon", "形状"}, {"color", "颜色"},
			{"size", "大小"}, {"show_names", "显示星名"}, {"id_star", "证认"},
			{"HIP", "HIP"}, {"Gaia", "Gaia"}, {"note", "备注"},
		};
		return cols;
	}

	explicit CatalogEntryModel(QObject* parent) : QAbstractTableModel(parent) {}

	void setEntries(const QJsonArray& entries)
	{
		beginResetModel();
		m_entries = entries;
		endResetModel();
	}
	QJsonArray entries() const { return m_entries; }

	//! The x/y column headers follow the selected coordinate system
	//! （赤经/赤纬， 黄经/黄纬， 入宿度/去极度， ...): the system is
	//! already chosen in the combo above the table, so the header
	//! shows only that system's wording.  Data keys stay x/y.
	void setCoordinateTitles(const QString& xTitle, const QString& yTitle)
	{
		if (m_xTitle == xTitle && m_yTitle == yTitle)
			return;
		m_xTitle = xTitle;
		m_yTitle = yTitle;
		emit headerDataChanged(Qt::Horizontal, 0, columns().size() - 1);
	}

	int rowCount(const QModelIndex& parent = QModelIndex()) const override
	{
		return parent.isValid() ? 0 : m_entries.size();
	}
	int columnCount(const QModelIndex& parent = QModelIndex()) const override
	{
		return parent.isValid() ? 0 : columns().size();
	}

	QVariant headerData(int section, Qt::Orientation orientation, int role) const override
	{
		if (role == Qt::DisplayRole && orientation == Qt::Horizontal
		    && section >= 0 && section < columns().size())
		{
			const QLatin1String key(columns().at(section).key);
			if (key == QLatin1String("x"))
				return m_xTitle;
			if (key == QLatin1String("y"))
				return m_yTitle;
			return QString::fromUtf8(columns().at(section).title);
		}
		if (role == Qt::DisplayRole && orientation == Qt::Vertical)
			return section + 1;
		return QVariant();
	}

	static QString valueToText(const QJsonValue& value)
	{
		if (value.isUndefined() || value.isNull())
			return QString();
		if (value.isBool())
			return value.toBool() ? QStringLiteral("是") : QStringLiteral("否");
		if (value.isArray())
		{
			QStringList parts;
			for (const QJsonValue& item : value.toArray())
				parts.append(valueToText(item));
			return parts.join(QStringLiteral(", "));
		}
		if (value.isDouble())
		{
			const double d = value.toDouble();
			if (d == static_cast<qint64>(d) && qAbs(d) < 9.0e15)
				return QString::number(static_cast<qint64>(d));
			return QString::number(d, 'g', 12);
		}
		return value.toString();
	}

	QVariant data(const QModelIndex& index, int role) const override
	{
		if (!index.isValid() || index.row() >= m_entries.size())
			return QVariant();
		const QJsonObject entry = m_entries.at(index.row()).toObject();
		const QString key = QString::fromLatin1(columns().at(index.column()).key);
		if (role == Qt::DisplayRole || role == Qt::EditRole)
			return valueToText(entry.value(key));
		if (role == Qt::BackgroundRole && key == QStringLiteral("color"))
		{
			const QColor color(QStringLiteral("#") + entry.value(key).toString().remove('#'));
			if (color.isValid())
				return color;
		}
		return QVariant();
	}

	Qt::ItemFlags flags(const QModelIndex& index) const override
	{
		return QAbstractTableModel::flags(index) | Qt::ItemIsEditable;
	}

	bool setData(const QModelIndex& index, const QVariant& value, int role) override
	{
		if (!index.isValid() || role != Qt::EditRole || index.row() >= m_entries.size())
			return false;
		const QString key = QString::fromLatin1(columns().at(index.column()).key);
		const QString text = value.toString().trimmed();
		QJsonObject entry = m_entries.at(index.row()).toObject();
		const QJsonValue old = entry.value(key);
		if (text.isEmpty() && key != QStringLiteral("name")
		    && key != QStringLiteral("x") && key != QStringLiteral("y"))
		{
			entry.remove(key);
		}
		else if (key == QStringLiteral("show_names"))
		{
			entry[key] = (text == QStringLiteral("是") || text.compare("true", Qt::CaseInsensitive) == 0
			              || text == QStringLiteral("1"));
		}
		else if (key == QStringLiteral("HIP"))
		{
			QJsonArray hips;
			for (const QString& part : text.split(QRegularExpression("[,，;；\\s]+"),
			                                      Qt::SkipEmptyParts))
			{
				bool ok = false;
				const int hip = part.toInt(&ok);
				hips.append(ok ? QJsonValue(hip) : QJsonValue(part));
			}
			entry[key] = hips;
		}
		else if (key == QStringLiteral("size"))
		{
			bool ok = false;
			const double size = text.toDouble(&ok);
			entry[key] = ok ? QJsonValue(size) : QJsonValue(text);
		}
		else if ((key == QStringLiteral("x") || key == QStringLiteral("y")
		          || key == QStringLiteral("Gaia")) && old.isDouble())
		{
			bool ok = false;
			const double number = text.toDouble(&ok);
			entry[key] = ok ? QJsonValue(number) : QJsonValue(text);
		}
		else
		{
			entry[key] = text;
		}
		m_entries[index.row()] = entry;
		emit dataChanged(index, index);
		return true;
	}

	void insertEntry(int row, const QJsonObject& entry)
	{
		row = qBound(0, row, m_entries.size());
		beginInsertRows(QModelIndex(), row, row);
		m_entries.insert(row, entry);
		endInsertRows();
	}

	void removeEntry(int row)
	{
		if (row < 0 || row >= m_entries.size())
			return;
		beginRemoveRows(QModelIndex(), row, row);
		m_entries.removeAt(row);
		endRemoveRows();
	}

private:
	QJsonArray m_entries;
	QString m_xTitle = QStringLiteral("赤经");
	QString m_yTitle = QStringLiteral("赤纬");
};

CatalogEntryModel* entryModel(QAbstractTableModel* model)
{
	return static_cast<CatalogEntryModel*>(model);
}

//! Dark list/table colours copied from the bundled style sheet
//! (data/gui/normalStyle.css, QListView rules).  The global sheet
//! styles QTreeView grey (rgb(76,77,80)) and leaves QTableView at the
//! platform default (white), while the bundled plug-ins' lists are
//! QListView-based and black; apply the QListView colours to this
//! dialog's tree and table so they match.
QString darkItemViewStyle(const QString& selector)
{
	return selector + QStringLiteral(
		" { background: rgb(31, 31, 31); alternate-background-color: rgb(38, 38, 38);"
		" color: rgb(170, 173, 164); border: none; }"
		" %1::item:hover { background-color: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,"
		" stop: 0 rgb(55, 55, 40), stop: 1 rgb(35, 35, 31)); }"
		" %1::item:selected { background-color: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,"
		" stop: 0 rgb(177, 130, 43), stop: 1 rgb(210, 207, 133)); color: rgb(0, 0, 0); }"
		" %1 QHeaderView::section { background-color: rgb(31, 31, 31);"
		" color: rgb(255, 255, 255); font: bold; border: none; }").arg(selector);
}

} // namespace

HistoricalStarCatalogsDialog::HistoricalStarCatalogsDialog(HistoricalStarCatalogs* plugin_)
	: StelDialog("HistoricalStarCatalogsDialog")
	, plugin(plugin_)
	, tabs(Q_NULLPTR)
	, catalogTree(Q_NULLPTR)
	, coordinateFileEdit(Q_NULLPTR)
	, fallbackSystemCombo(Q_NULLPTR)
	, directoryLabel(Q_NULLPTR)
	, editorFileLabel(Q_NULLPTR)
	, editorCatalogCombo(Q_NULLPTR)
	, editorIdEdit(Q_NULLPTR)
	, editorSystemCombo(Q_NULLPTR)
	, editorEpochEdit(Q_NULLPTR)
	, editorUseEpochCheck(Q_NULLPTR)
	, editorShowCheck(Q_NULLPTR)
	, editorShowNamesCheck(Q_NULLPTR)
	, editorSearchCheck(Q_NULLPTR)
	, editorDefaultIconCombo(Q_NULLPTR)
	, editorDefaultSizeSpin(Q_NULLPTR)
	, editorDefaultColorEdit(Q_NULLPTR)
	, editorDescriptionEdit(Q_NULLPTR)
	, editorSearchEdit(Q_NULLPTR)
	, editorTable(Q_NULLPTR)
	, editorModel(Q_NULLPTR)
	, editorProxy(Q_NULLPTR)
	, manualNameEdit(Q_NULLPTR)
	, manualSystemCombo(Q_NULLPTR)
	, manualXLabel(Q_NULLPTR)
	, manualYLabel(Q_NULLPTR)
	, manualXEdit(Q_NULLPTR)
	, manualYEdit(Q_NULLPTR)
	, manualMansionCombo(Q_NULLPTR)
	, manualMansionLabel(Q_NULLPTR)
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
	// Zero margins/spacing and the "titleBar" object name, as in the
	// bundled plug-ins' .ui files: normalStyle.css paints the black
	// gradient via the QFrame#titleBar selector, which only matches
	// when the object name is set (the .ui name="titleBar").
	QVBoxLayout* mainLayout = new QVBoxLayout(dialog);
	mainLayout->setContentsMargins(0, 0, 0, 0);
	mainLayout->setSpacing(0);

	TitleBar* titleBar = new TitleBar(dialog);
	titleBar->setObjectName(QStringLiteral("titleBar"));
	titleBar->setTitle(q_("Historical Star Catalogs"));
	mainLayout->addWidget(titleBar);
	connect(titleBar, &TitleBar::closeClicked, this, &StelDialog::close);
	connect(titleBar, &TitleBar::movedTo, this, &StelDialog::handleMovedTo);

	// Tab layout as in the bundled plug-ins (Satellites, Exoplanets, ...).
	tabs = new QTabWidget(dialog);
	tabs->addTab(createCatalogTab(), QStringLiteral("星表"));
	tabs->addTab(createEditorTab(), QStringLiteral("星表编辑"));
	tabs->addTab(createManualTab(), QStringLiteral("手动标星"));
	tabs->addTab(createAboutTab(), q_("About"));
	mainLayout->addWidget(tabs, 1);

	statusLabel = new QLabel(dialog);
	statusLabel->setWordWrap(true);
	statusLabel->setContentsMargins(6, 2, 6, 6);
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
	setStatus(QStringLiteral("天空中现有星表标识 %1 个，手动标星 %2 个。")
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
	QPushButton* openDirectoryButton = new QPushButton(QStringLiteral("打开自带星表目录"), tab);
	QPushButton* openUserDirectoryButton = new QPushButton(QStringLiteral("打开用户星表目录"), tab);
	directoryLayout->addWidget(directoryLabel, 1);
	directoryLayout->addWidget(openDirectoryButton);
	directoryLayout->addWidget(openUserDirectoryButton);
	layout->addLayout(directoryLayout);
	connect(openDirectoryButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::openCatalogDirectory);
	connect(openUserDirectoryButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::openUserCatalogDirectory);

	catalogTree = new QTreeWidget(tab);
	catalogTree->setStyleSheet(darkItemViewStyle(QStringLiteral("QTreeWidget")));
	catalogTree->setHeaderHidden(true);
	catalogTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
	catalogTree->setToolTip(QStringLiteral("双击条目在文件管理器中定位对应文件；选中后可点「编辑选中星表」"));
	layout->addWidget(catalogTree, 1);
	connect(catalogTree, &QTreeWidget::itemDoubleClicked, this,
	        [this](QTreeWidgetItem* item, int){ openCatalogFile(item); });

	QHBoxLayout* selectionLayout = new QHBoxLayout();
	QPushButton* selectAllButton = new QPushButton(q_("Select all"), tab);
	QPushButton* deselectAllButton = new QPushButton(q_("Deselect all"), tab);
	QPushButton* refreshButton = new QPushButton(q_("Refresh list"), tab);
	QPushButton* openFileButton = new QPushButton(QStringLiteral("定位选中文件"), tab);
	QPushButton* editButton = new QPushButton(QStringLiteral("编辑选中星表"), tab);
	QPushButton* deleteUserButton = new QPushButton(QStringLiteral("删除用户星表"), tab);
	selectionLayout->addWidget(selectAllButton);
	selectionLayout->addWidget(deselectAllButton);
	selectionLayout->addWidget(refreshButton);
	selectionLayout->addWidget(openFileButton);
	selectionLayout->addWidget(editButton);
	selectionLayout->addWidget(deleteUserButton);
	layout->addLayout(selectionLayout);
	connect(selectAllButton, &QPushButton::clicked, catalogTree, &QTreeWidget::selectAll);
	connect(deselectAllButton, &QPushButton::clicked, catalogTree, &QTreeWidget::clearSelection);
	connect(refreshButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::refreshCatalogList);
	connect(openFileButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::openSelectedCatalogFile);
	connect(editButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::editSelectedCatalog);
	connect(deleteUserButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::deleteSelectedUserCatalog);

	QHBoxLayout* loadLayout = new QHBoxLayout();
	QPushButton* clearButton = new QPushButton(QStringLiteral("清屏（星表）"), tab);
	clearButton->setToolTip(QStringLiteral("只清除星表标识，手动标星保留"));
	QPushButton* loadClearButton = new QPushButton(QStringLiteral("清屏并加载选中文件"), tab);
	QPushButton* loadButton = new QPushButton(QStringLiteral("加载选中文件"), tab);
	loadLayout->addWidget(clearButton);
	loadLayout->addWidget(loadClearButton);
	loadLayout->addWidget(loadButton);
	layout->addLayout(loadLayout);
	connect(clearButton, &QPushButton::clicked, plugin, &HistoricalStarCatalogs::clearMarkers);
	connect(loadClearButton, &QPushButton::clicked, this, [this](){ loadSelected(true); });
	connect(loadButton, &QPushButton::clicked, this, [this](){ loadSelected(false); });

	QGroupBox* importGroup = new QGroupBox(QStringLiteral("导入坐标 JSON（添加为用户自定义星表）"), tab);
	QVBoxLayout* importGroupLayout = new QVBoxLayout(importGroup);
	QHBoxLayout* importLayout = new QHBoxLayout();
	coordinateFileEdit = new QLineEdit(importGroup);
	coordinateFileEdit->setPlaceholderText(q_("Coordinate data file (.json)"));
	QPushButton* browseButton = new QPushButton(q_("Browse..."), importGroup);
	QPushButton* importButton = new QPushButton(QStringLiteral("添加并加载"), importGroup);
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
	fillCoordinateSystemCombo(fallbackSystemCombo,
	                          {QStringLiteral("equatorialJ2000"), QStringLiteral("equatorial"),
	                           QStringLiteral("eclipticJ2000"), QStringLiteral("ecliptic"),
	                           QStringLiteral("horizontal"), QStringLiteral("galactic"),
	                           QStringLiteral("supergalactic")});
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

QList<QTreeWidgetItem*> HistoricalStarCatalogsDialog::selectedCatalogItems() const
{
	QList<QTreeWidgetItem*> result;
	for (QTreeWidgetItem* item : catalogTree->selectedItems())
	{
		if (!item->data(0, Qt::UserRole).toString().isEmpty())
			result.append(item);
	}
	return result;
}

void HistoricalStarCatalogsDialog::refreshCatalogList()
{
	if (!catalogTree)
		return;
	catalogTree->clear();
	QTreeWidgetItem* bundledGroup = new QTreeWidgetItem(catalogTree,
		{QStringLiteral("软件自带")});
	QTreeWidgetItem* userGroup = new QTreeWidgetItem(catalogTree,
		{QStringLiteral("用户自定义")});
	int bundledCount = 0;
	int userCount = 0;
	for (const auto& info : plugin->catalogFileInfos())
	{
		QTreeWidgetItem* item = new QTreeWidgetItem(
			info.userCatalog ? userGroup : bundledGroup, {info.displayName});
		item->setData(0, Qt::UserRole, info.filePath);
		item->setData(0, Qt::UserRole + 1, info.userCatalog);
		item->setToolTip(0, info.filePath);
		if (info.userCatalog) ++userCount; else ++bundledCount;
	}
	bundledGroup->setText(0, QStringLiteral("软件自带（%1）").arg(bundledCount));
	userGroup->setText(0, QStringLiteral("用户自定义（%1）").arg(userCount));
	catalogTree->expandAll();

	const QString dir = plugin->catalogDirectory();
	if (dir.isEmpty())
		directoryLabel->setText(QStringLiteral("未找到自带星表目录。用户星表目录: %1")
		                        .arg(plugin->userCatalogDirectory()));
	else
		directoryLabel->setText(QStringLiteral("自带星表目录: %1\n用户星表目录: %2")
		                        .arg(dir, plugin->userCatalogDirectory()));
}

void HistoricalStarCatalogsDialog::loadSelected(bool clearFirst)
{
	if (clearFirst)
		plugin->clearMarkers();
	const QList<QTreeWidgetItem*> selected = selectedCatalogItems();
	if (selected.isEmpty())
	{
		setStatus(QStringLiteral("请先选中一部星表。"));
		return;
	}
	for (QTreeWidgetItem* item : selected)
		plugin->loadCatalogFile(item->data(0, Qt::UserRole).toString());
}

void HistoricalStarCatalogsDialog::browseCoordinateFile()
{
	// Parent dialogs to the main view, not to this dialog widget (which
	// lives in a QGraphicsProxyWidget; top-level dialogs parented to it
	// open blank on Windows), and use Qt's own dialog implementation.
	QString startDir = plugin->userCatalogDirectory();
	if (!QDir(startDir).exists())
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
	QString error;
	const QString userPath = plugin->importUserCatalog(filePath, &error);
	if (userPath.isEmpty())
	{
		setStatus(error);
		return;
	}
	refreshCatalogList();
	plugin->loadCatalogFile(userPath);
	setStatus(QStringLiteral("已添加为用户自定义星表并加载: %1").arg(QFileInfo(userPath).fileName()));
}

void HistoricalStarCatalogsDialog::openCatalogDirectory()
{
	const QString dir = plugin->catalogDirectory();
	if (dir.isEmpty() || !QDir(dir).exists())
	{
		setStatus(QStringLiteral("找不到自带星表目录，请先确认数据目录存在。"));
		return;
	}
	if (!QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))
		setStatus(QStringLiteral("无法打开星表目录: %1").arg(dir));
}

void HistoricalStarCatalogsDialog::openUserCatalogDirectory()
{
	const QString dir = plugin->userCatalogDirectory(true);
	if (!QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))
		setStatus(QStringLiteral("无法打开用户星表目录: %1").arg(dir));
}

void HistoricalStarCatalogsDialog::openSelectedCatalogFile()
{
	const QList<QTreeWidgetItem*> selected = selectedCatalogItems();
	if (selected.isEmpty())
	{
		setStatus(QStringLiteral("请先选中一部星表。"));
		return;
	}
	openCatalogFile(selected.first());
}

void HistoricalStarCatalogsDialog::openCatalogFile(QTreeWidgetItem* item)
{
	if (!item)
		return;
	const QString filePath = item->data(0, Qt::UserRole).toString();
	if (filePath.isEmpty() || !QFileInfo::exists(filePath))
		return;
	// Reveal in the file manager instead of opening the .json itself
	// (broken .json associations on Windows flash and close).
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

void HistoricalStarCatalogsDialog::deleteSelectedUserCatalog()
{
	const QList<QTreeWidgetItem*> selected = selectedCatalogItems();
	if (selected.isEmpty())
	{
		setStatus(QStringLiteral("请先选中要删除的用户自定义星表。"));
		return;
	}
	for (QTreeWidgetItem* item : selected)
	{
		if (!item->data(0, Qt::UserRole + 1).toBool())
		{
			setStatus(QStringLiteral("软件自带星表不能删除: %1").arg(item->text(0)));
			return;
		}
	}
	QMessageBox box(&StelMainView::getInstance());
	box.setWindowTitle(QStringLiteral("删除用户自定义星表"));
	box.setText(QStringLiteral("确定删除选中的 %1 个用户自定义星表文件吗？此操作不可恢复。")
	            .arg(selected.size()));
	box.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
	box.setDefaultButton(QMessageBox::No);
	if (box.exec() != QMessageBox::Yes)
		return;
	for (QTreeWidgetItem* item : selected)
	{
		QString error;
		if (!plugin->deleteUserCatalog(item->data(0, Qt::UserRole).toString(), &error))
		{
			setStatus(error);
			break;
		}
	}
	refreshCatalogList();
	setStatus(QStringLiteral("已删除用户自定义星表。"));
}

QWidget* HistoricalStarCatalogsDialog::createEditorTab()
{
	QWidget* tab = new QWidget(dialog);
	QVBoxLayout* layout = new QVBoxLayout(tab);
	layout->setContentsMargins(6, 6, 6, 6);
	layout->setSpacing(6);

	editorFileLabel = new QLabel(QStringLiteral("尚未打开星表。请在「星表」页选中一部星表，点「编辑选中星表」。"), tab);
	editorFileLabel->setWordWrap(true);
	layout->addWidget(editorFileLabel);

	QHBoxLayout* catalogLayout = new QHBoxLayout();
	catalogLayout->addWidget(new QLabel(QStringLiteral("文件内的星表:"), tab));
	editorCatalogCombo = new QComboBox(tab);
	catalogLayout->addWidget(editorCatalogCombo, 1);
	layout->addLayout(catalogLayout);
	connect(editorCatalogCombo, qOverload<int>(&QComboBox::currentIndexChanged),
	        this, &HistoricalStarCatalogsDialog::editorCatalogIndexChanged);

	QGroupBox* infoGroup = new QGroupBox(QStringLiteral("星表信息"), tab);
	QFormLayout* form = new QFormLayout(infoGroup);
	editorIdEdit = new QLineEdit(infoGroup);
	form->addRow(QStringLiteral("星表名称 (id):"), editorIdEdit);
	editorSystemCombo = new QComboBox(infoGroup);
	editorSystemCombo->setEditable(true);
	fillCoordinateSystemCombo(editorSystemCombo);
	form->addRow(QStringLiteral("坐标系:"), editorSystemCombo);
	QHBoxLayout* epochLayout = new QHBoxLayout();
	editorEpochEdit = new QLineEdit(infoGroup);
	editorEpochEdit->setPlaceholderText(QStringLiteral("如 J1052.0000"));
	editorUseEpochCheck = new QCheckBox(QStringLiteral("按历元换算"), infoGroup);
	epochLayout->addWidget(editorEpochEdit, 1);
	epochLayout->addWidget(editorUseEpochCheck);
	form->addRow(QStringLiteral("历元 (epoch):"), epochLayout);
	QHBoxLayout* flagsLayout = new QHBoxLayout();
	editorShowCheck = new QCheckBox(QStringLiteral("显示"), infoGroup);
	editorShowNamesCheck = new QCheckBox(QStringLiteral("显示星名"), infoGroup);
	editorSearchCheck = new QCheckBox(QStringLiteral("加入搜索"), infoGroup);
	flagsLayout->addWidget(editorShowCheck);
	flagsLayout->addWidget(editorShowNamesCheck);
	flagsLayout->addWidget(editorSearchCheck);
	flagsLayout->addStretch(1);
	form->addRow(QStringLiteral("选项:"), flagsLayout);
	QHBoxLayout* defaultLayout = new QHBoxLayout();
	editorDefaultIconCombo = new QComboBox(infoGroup);
	editorDefaultIconCombo->addItem(QStringLiteral("十字"), "cross");
	editorDefaultIconCombo->addItem(QStringLiteral("圆圈"), "circle");
	editorDefaultIconCombo->addItem(QStringLiteral("圆点"), "dot");
	editorDefaultSizeSpin = new QSpinBox(infoGroup);
	editorDefaultSizeSpin->setRange(0, 7);
	editorDefaultColorEdit = new QLineEdit(infoGroup);
	editorDefaultColorEdit->setPlaceholderText(QStringLiteral("如 ffcc00"));
	defaultLayout->addWidget(new QLabel(QStringLiteral("形状:"), infoGroup));
	defaultLayout->addWidget(editorDefaultIconCombo);
	defaultLayout->addWidget(new QLabel(QStringLiteral("大小:"), infoGroup));
	defaultLayout->addWidget(editorDefaultSizeSpin);
	defaultLayout->addWidget(new QLabel(QStringLiteral("颜色:"), infoGroup));
	defaultLayout->addWidget(editorDefaultColorEdit, 1);
	form->addRow(QStringLiteral("默认标识:"), defaultLayout);
	editorDescriptionEdit = new QLineEdit(infoGroup);
	form->addRow(QStringLiteral("说明:"), editorDescriptionEdit);
	layout->addWidget(infoGroup);

	QHBoxLayout* searchLayout = new QHBoxLayout();
	editorSearchEdit = new QLineEdit(tab);
	editorSearchEdit->setPlaceholderText(QStringLiteral("搜索条目（星名、宿、证认、HIP…），大星表请先搜索再编辑"));
	searchLayout->addWidget(editorSearchEdit, 1);
	QPushButton* insertBeforeButton = new QPushButton(QStringLiteral("在选中行前插入"), tab);
	QPushButton* insertAfterButton = new QPushButton(QStringLiteral("在选中行后插入"), tab);
	insertBeforeButton->setToolTip(QStringLiteral("未选中行时追加到末尾；也可右键表格行插入"));
	insertAfterButton->setToolTip(QStringLiteral("未选中行时追加到末尾；也可右键表格行插入"));
	QPushButton* deleteEntryButton = new QPushButton(QStringLiteral("删除选中条目"), tab);
	searchLayout->addWidget(insertBeforeButton);
	searchLayout->addWidget(insertAfterButton);
	searchLayout->addWidget(deleteEntryButton);
	layout->addLayout(searchLayout);
	connect(insertBeforeButton, &QPushButton::clicked,
	        this, [this](){ editorInsertEntry(false); });
	connect(insertAfterButton, &QPushButton::clicked,
	        this, [this](){ editorInsertEntry(true); });
	connect(deleteEntryButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::editorDeleteEntry);

	editorModel = new CatalogEntryModel(this);
	editorProxy = new QSortFilterProxyModel(this);
	editorProxy->setSourceModel(editorModel);
	editorProxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
	editorProxy->setFilterKeyColumn(-1);
	editorTable = new QTableView(tab);
	editorTable->setStyleSheet(darkItemViewStyle(QStringLiteral("QTableView"))
	                           + QStringLiteral(" QTableView { gridline-color: rgb(60, 60, 60); }"));
	editorTable->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(editorTable, &QTableView::customContextMenuRequested, this,
	        [this](const QPoint& pos){
		        const QModelIndex index = editorTable->indexAt(pos);
		        if (index.isValid())
			        editorTable->setCurrentIndex(index);
		        QMenu menu(editorTable);
		        menu.addAction(QStringLiteral("在选中行前插入"),
		                       this, [this](){ editorInsertEntry(false); });
		        menu.addAction(QStringLiteral("在选中行后插入"),
		                       this, [this](){ editorInsertEntry(true); });
		        menu.addAction(QStringLiteral("删除选中条目"),
		                       this, &HistoricalStarCatalogsDialog::editorDeleteEntry);
		        menu.exec(editorTable->viewport()->mapToGlobal(pos));
	        });
	editorTable->setModel(editorProxy);
	editorTable->setSelectionBehavior(QAbstractItemView::SelectRows);
	editorTable->setSelectionMode(QAbstractItemView::SingleSelection);
	editorTable->setAlternatingRowColors(true);
	editorTable->horizontalHeader()->setStretchLastSection(true);
	editorTable->verticalHeader()->setDefaultSectionSize(20);
	layout->addWidget(editorTable, 1);
	connect(editorSearchEdit, &QLineEdit::textChanged,
	        editorProxy, &QSortFilterProxyModel::setFilterFixedString);
	connect(editorModel, &QAbstractTableModel::dataChanged, this,
	        [this](){ editorDirty = true; });
	// The 所在宿 column only applies to 入宿度/去极度; follow the
	// coordinate-system combo (editable, so watch the text).
	connect(editorSystemCombo, &QComboBox::currentTextChanged, this,
	        [this](){ updateEditorMansionColumn(); });
	updateEditorMansionColumn();

	QHBoxLayout* saveLayout = new QHBoxLayout();
	QPushButton* saveButton = new QPushButton(QStringLiteral("保存"), tab);
	saveButton->setToolTip(QStringLiteral("自带星表保存时另存为用户自定义星表，不覆盖软件自带文件"));
	QPushButton* saveReloadButton = new QPushButton(QStringLiteral("保存并加载到天空"), tab);
	QPushButton* reloadButton = new QPushButton(QStringLiteral("重新加载到天空"), tab);
	saveLayout->addWidget(saveButton);
	saveLayout->addWidget(saveReloadButton);
	saveLayout->addWidget(reloadButton);
	layout->addLayout(saveLayout);
	connect(saveButton, &QPushButton::clicked, this, [this](){ editorSave(false); });
	connect(saveReloadButton, &QPushButton::clicked, this, [this](){ editorSave(true); });
	connect(reloadButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::editorReload);

	return tab;
}

void HistoricalStarCatalogsDialog::editSelectedCatalog()
{
	const QList<QTreeWidgetItem*> selected = selectedCatalogItems();
	if (selected.isEmpty())
	{
		setStatus(QStringLiteral("请先在列表中选中要编辑的星表。"));
		return;
	}
	QTreeWidgetItem* item = selected.first();
	if (editorLoadFile(item->data(0, Qt::UserRole).toString(),
	                   item->data(0, Qt::UserRole + 1).toBool()))
		tabs->setCurrentIndex(1);
}

bool HistoricalStarCatalogsDialog::editorLoadFile(const QString& filePath, bool userCatalog)
{
	QFile file(filePath);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		setStatus(QStringLiteral("无法打开星表文件: %1").arg(filePath));
		return false;
	}
	QJsonParseError parseError;
	QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
	file.close();
	if (parseError.error != QJsonParseError::NoError
	    || !(document.isArray() || document.isObject()))
	{
		setStatus(QStringLiteral("星表文件格式不正确: %1").arg(parseError.errorString()));
		return false;
	}
	editorDocument = document;
	editorFilePath = filePath;
	editorUserCatalog = userCatalog;
	editorDirty = false;
	editorCurrentIndex = -1;

	const QJsonArray catalogs = document.isArray() ? document.array()
	                                               : QJsonArray{document.object()};
	editorCatalogCombo->blockSignals(true);
	editorCatalogCombo->clear();
	for (int i = 0; i < catalogs.size(); ++i)
	{
		const QString id = catalogs.at(i).toObject().value("id").toString();
		editorCatalogCombo->addItem(id.isEmpty()
			? QStringLiteral("星表 %1").arg(i + 1) : id);
	}
	editorCatalogCombo->blockSignals(false);
	editorFileLabel->setText(QStringLiteral("正在编辑%1: %2（共 %3 部星表）%4")
		.arg(userCatalog ? QStringLiteral("用户自定义星表") : QStringLiteral("软件自带星表"),
		     QFileInfo(filePath).fileName())
		.arg(catalogs.size())
		.arg(userCatalog ? QString()
		                 : QStringLiteral("。保存时将另存为用户自定义星表，不会覆盖自带文件。")));
	if (!catalogs.isEmpty())
	{
		editorCatalogCombo->setCurrentIndex(0);
		editorShowCatalog(0);
	}
	setStatus(QStringLiteral("已打开星表编辑: %1").arg(QFileInfo(filePath).fileName()));
	return true;
}

void HistoricalStarCatalogsDialog::editorShowCatalog(int index)
{
	const QJsonArray catalogs = editorDocument.isArray() ? editorDocument.array()
	                                                     : QJsonArray{editorDocument.object()};
	if (index < 0 || index >= catalogs.size())
		return;
	editorCurrentIndex = index;
	const QJsonObject catalog = catalogs.at(index).toObject();
	editorIdEdit->setText(catalog.value("id").toString());
	const QString system = catalog.value("coordinate_system").toString();
	const int systemIndex = editorSystemCombo->findData(system);
	if (systemIndex >= 0)
		editorSystemCombo->setCurrentIndex(systemIndex);
	else
		editorSystemCombo->setEditText(system);
	editorEpochEdit->setText(catalog.value("epoch").toString());
	editorUseEpochCheck->setChecked(catalog.value("use_epoch").toBool(false));
	editorShowCheck->setChecked(catalog.value("show").toBool(true));
	editorShowNamesCheck->setChecked(catalog.value("show_names").toBool(true));
	editorSearchCheck->setChecked(catalog.value("update_search_lists").toBool(false));
	const int iconIndex = editorDefaultIconCombo->findData(
		catalog.value("default_icon").toString(QStringLiteral("cross")));
	editorDefaultIconCombo->setCurrentIndex(iconIndex >= 0 ? iconIndex : 0);
	editorDefaultSizeSpin->setValue(catalog.value("default_size").toInt(4));
	editorDefaultColorEdit->setText(catalog.value("default_color").toString());
	editorDescriptionEdit->setText(catalog.value("data_description").toString());
	entryModel(editorModel)->setEntries(catalog.value("data").toArray());
	updateEditorMansionColumn();
	editorDirty = false;
}

//! JSON key for the editor combo's current text: a listed display
//! name (or a typed key) resolves through the shared table; an
//! unknown typed value is kept verbatim so foreign systems survive
//! an edit round-trip.
QString HistoricalStarCatalogsDialog::editorCoordinateSystemKey() const
{
	const QString text = editorSystemCombo->currentText().trimmed();
	const CoordinateSystemInfo* info = coordinateSystemInfo(text);
	return info ? QString::fromLatin1(info->key) : text;
}

//! Follow the editor's coordinate system in the table: the x/y
//! headers show only that system's wording （赤经/赤纬， 黄经/黄纬，
//! 入宿度/去极度， 方位角/高度角， 银经/银纬， ...), and the 所在宿
//! (mansion) column shows only for 入宿度/去极度 (equatorial_cn),
//! the only system that uses it.  Hiding is display-only: the
//! underlying entry data keeps any mansion field unchanged.
void HistoricalStarCatalogsDialog::updateEditorMansionColumn()
{
	if (editorTable == Q_NULLPTR || editorSystemCombo == Q_NULLPTR)
		return;
	const CoordinateSystemInfo* info =
	        coordinateSystemInfo(editorCoordinateSystemKey());
	if (info && editorModel)
		entryModel(editorModel)->setCoordinateTitles(
	                QString::fromUtf8(info->xTitle), QString::fromUtf8(info->yTitle));
	int mansionColumn = -1;
	const auto& cols = CatalogEntryModel::columns();
	for (int i = 0; i < cols.size(); ++i)
	{
		if (QLatin1String(cols.at(i).key) == QLatin1String("mansion"))
		{
			mansionColumn = i;
			break;
		}
	}
	if (mansionColumn < 0)
		return;
	const bool cn = (editorCoordinateSystemKey() == QStringLiteral("equatorial_cn"));
	editorTable->setColumnHidden(mansionColumn, !cn);
}

void HistoricalStarCatalogsDialog::editorApplyCatalogFields()
{
	if (editorCurrentIndex < 0)
		return;
	QJsonArray catalogs = editorDocument.isArray() ? editorDocument.array()
	                                               : QJsonArray{editorDocument.object()};
	if (editorCurrentIndex >= catalogs.size())
		return;
	QJsonObject catalog = catalogs.at(editorCurrentIndex).toObject();
	// Only the fields shown in the form are touched; every other field
	// (json_author, source, mansions, unknown keys, ...) is preserved.
	catalog["id"] = editorIdEdit->text().trimmed();
	catalog["coordinate_system"] = editorCoordinateSystemKey();
	if (editorEpochEdit->text().trimmed().isEmpty())
		catalog.remove("epoch");
	else
		catalog["epoch"] = editorEpochEdit->text().trimmed();
	catalog["use_epoch"] = editorUseEpochCheck->isChecked();
	catalog["show"] = editorShowCheck->isChecked();
	catalog["show_names"] = editorShowNamesCheck->isChecked();
	catalog["update_search_lists"] = editorSearchCheck->isChecked();
	catalog["default_icon"] = editorDefaultIconCombo->currentData().toString();
	catalog["default_size"] = editorDefaultSizeSpin->value();
	if (editorDefaultColorEdit->text().trimmed().isEmpty())
		catalog.remove("default_color");
	else
		catalog["default_color"] = editorDefaultColorEdit->text().trimmed().remove('#');
	if (editorDescriptionEdit->text().trimmed().isEmpty())
		catalog.remove("data_description");
	else
		catalog["data_description"] = editorDescriptionEdit->text().trimmed();
	catalog["data"] = entryModel(editorModel)->entries();
	catalogs[editorCurrentIndex] = catalog;
	editorDocument = editorDocument.isArray() ? QJsonDocument(catalogs)
	                                          : QJsonDocument(catalogs.first().toObject());
}

void HistoricalStarCatalogsDialog::editorCatalogIndexChanged(int index)
{
	if (index == editorCurrentIndex || index < 0)
		return;
	editorApplyCatalogFields();
	editorShowCatalog(index);
}

void HistoricalStarCatalogsDialog::editorInsertEntry(bool afterCurrent)
{
	if (editorCurrentIndex < 0)
	{
		setStatus(QStringLiteral("请先打开一部星表再新增条目。"));
		return;
	}
	// Insert relative to the selected row in source-model terms, so
	// the position is also correct while a search filter is active;
	// without a selection the new entry goes to the end.
	const QModelIndex current = editorTable->currentIndex();
	int row = entryModel(editorModel)->rowCount();
	if (current.isValid())
		row = editorProxy->mapToSource(current).row() + (afterCurrent ? 1 : 0);
	QJsonObject entry;
	entry["name"] = QStringLiteral("新星名");
	entry["x"] = QString();
	entry["y"] = QString();
	entryModel(editorModel)->insertEntry(row, entry);
	editorDirty = true;
	const QModelIndex proxy = editorProxy->mapFromSource(editorModel->index(row, 0));
	if (proxy.isValid())
	{
		editorTable->setCurrentIndex(proxy);
		editorTable->scrollTo(proxy);
		editorTable->edit(proxy);
		setStatus(QStringLiteral("已在第 %1 行插入新条目，保存后生效。").arg(row + 1));
	}
	else
	{
		setStatus(QStringLiteral("已在第 %1 行插入新条目（当前搜索过滤下不可见，请清空搜索框查看）。").arg(row + 1));
	}
}

void HistoricalStarCatalogsDialog::editorDeleteEntry()
{
	const QModelIndex current = editorTable->currentIndex();
	if (!current.isValid())
	{
		setStatus(QStringLiteral("请先选中要删除的条目行。"));
		return;
	}
	entryModel(editorModel)->removeEntry(editorProxy->mapToSource(current).row());
	editorDirty = true;
	setStatus(QStringLiteral("已删除选中条目，保存后生效。"));
}

bool HistoricalStarCatalogsDialog::editorValidate(QString* error, int* badRow)
{
	const QJsonArray entries = entryModel(editorModel)->entries();
	const QRegularExpression colorRx(QStringLiteral("^#?[0-9a-fA-F]{6}$"));
	for (int row = 0; row < entries.size(); ++row)
	{
		const QJsonObject entry = entries.at(row).toObject();
		QString problem;
		if (entry.value("name").toString().trimmed().isEmpty())
			problem = QStringLiteral("星名不能为空");
		else if (CatalogEntryModel::valueToText(entry.value("x")).trimmed().isEmpty()
		         || CatalogEntryModel::valueToText(entry.value("y")).trimmed().isEmpty())
			problem = QStringLiteral("坐标 x、y 不能为空");
		else if (entry.contains("color")
		         && !colorRx.match(entry.value("color").toString()).hasMatch())
			problem = QStringLiteral("颜色应为 6 位十六进制，如 ffcc00");
		else if (entry.contains("size")
		         && (entry.value("size").toDouble(-1) < 0 || entry.value("size").toDouble(-1) > 7))
			problem = QStringLiteral("大小应在 0–7 之间");
		else if (entry.contains("icon")
		         && !QStringList{"cross", "circle", "dot"}.contains(entry.value("icon").toString()))
			problem = QStringLiteral("形状应为 cross、circle 或 dot");
		if (!problem.isEmpty())
		{
			if (error)
				*error = QStringLiteral("第 %1 行有误：%2。").arg(row + 1).arg(problem);
			if (badRow)
				*badRow = row;
			return false;
		}
	}
	const QString defaultColor = editorDefaultColorEdit->text().trimmed();
	if (!defaultColor.isEmpty() && !colorRx.match(defaultColor).hasMatch())
	{
		if (error)
			*error = QStringLiteral("默认颜色应为 6 位十六进制，如 ffcc00。");
		if (badRow)
			*badRow = -1;
		return false;
	}
	return true;
}

bool HistoricalStarCatalogsDialog::editorWriteFile(const QString& filePath, QString* error)
{
	QFile file(filePath);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
	{
		if (error)
			*error = QStringLiteral("无法写入文件: %1").arg(filePath);
		return false;
	}
	file.write(editorDocument.toJson(QJsonDocument::Indented));
	file.close();
	return true;
}

void HistoricalStarCatalogsDialog::editorSave(bool reloadAfter)
{
	if (editorCurrentIndex < 0 || editorFilePath.isEmpty())
	{
		setStatus(QStringLiteral("请先打开一部星表再保存。"));
		return;
	}
	QString error;
	int badRow = -1;
	if (!editorValidate(&error, &badRow))
	{
		setStatus(error);
		if (badRow >= 0)
		{
			editorSearchEdit->clear();
			const QModelIndex proxy = editorProxy->mapFromSource(editorModel->index(badRow, 0));
			if (proxy.isValid())
			{
				editorTable->setCurrentIndex(proxy);
				editorTable->scrollTo(proxy);
			}
		}
		return;
	}
	editorApplyCatalogFields();

	QString targetPath = editorFilePath;
	if (!editorUserCatalog)
	{
		// Bundled catalogues are never overwritten: save a user copy.
		const QString userDir = plugin->userCatalogDirectory(true);
		QFileDialog fileDialog(&StelMainView::getInstance(),
		                       QStringLiteral("另存为用户自定义星表"),
		                       QDir(userDir).filePath(QFileInfo(editorFilePath).fileName()),
		                       q_("JSON files (*.json)"));
		fileDialog.setAcceptMode(QFileDialog::AcceptSave);
		fileDialog.setDefaultSuffix(QStringLiteral("json"));
		fileDialog.setOption(QFileDialog::DontUseNativeDialog, true);
		if (fileDialog.exec() != QDialog::Accepted || fileDialog.selectedFiles().isEmpty())
			return;
		targetPath = fileDialog.selectedFiles().first();
		if (!targetPath.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive))
			targetPath += QStringLiteral(".json");
	}
	if (!editorWriteFile(targetPath, &error))
	{
		setStatus(error);
		return;
	}
	editorDirty = false;
	const bool nowUser = QFileInfo(targetPath).absolutePath()
		== QDir(plugin->userCatalogDirectory()).absolutePath();
	editorFilePath = targetPath;
	editorUserCatalog = nowUser;
	refreshCatalogList();
	setStatus(QStringLiteral("已保存星表: %1").arg(QFileInfo(targetPath).fileName()));
	if (reloadAfter)
		editorReload();
}

void HistoricalStarCatalogsDialog::editorReload()
{
	if (editorFilePath.isEmpty() || !QFileInfo::exists(editorFilePath))
	{
		setStatus(QStringLiteral("请先保存星表，再加载到天空。"));
		return;
	}
	plugin->clearMarkers();
	plugin->loadCatalogFile(editorFilePath);
}
QWidget* HistoricalStarCatalogsDialog::createManualTab()
{
	QWidget* tab = new QWidget(dialog);
	QVBoxLayout* layout = new QVBoxLayout(tab);
	layout->setContentsMargins(6, 6, 6, 6);
	layout->setSpacing(6);

	QGroupBox* formGroup = new QGroupBox(QStringLiteral("添加星位标识"), tab);
	QFormLayout* form = new QFormLayout(formGroup);

	manualNameEdit = new QLineEdit(formGroup);
	manualNameEdit->setPlaceholderText(QStringLiteral("古代星名 / 民间星名"));
	form->addRow(QStringLiteral("星名:"), manualNameEdit);

	manualSystemCombo = new QComboBox(formGroup);
	fillCoordinateSystemCombo(manualSystemCombo,
	                          {QStringLiteral("equatorialJ2000"), QStringLiteral("equatorial"),
	                           QStringLiteral("eclipticJ2000"), QStringLiteral("ecliptic"),
	                           QStringLiteral("equatorial_cn")});
	form->addRow(QStringLiteral("坐标系:"), manualSystemCombo);

	manualMansionLabel = new QLabel(QStringLiteral("所在宿:"), formGroup);
	manualMansionCombo = new QComboBox(formGroup);
	manualMansionCombo->addItems(HistoricalStarCatalogs::mansionNames());
	form->addRow(manualMansionLabel, manualMansionCombo);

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

	QGroupBox* listGroup = new QGroupBox(QStringLiteral("已添加的星位标识"), tab);
	QVBoxLayout* listLayout = new QVBoxLayout(listGroup);
	manualListWidget = new QListWidget(listGroup);
	listLayout->addWidget(manualListWidget, 1);
	QHBoxLayout* listButtonLayout = new QHBoxLayout();
	QPushButton* deleteButton = new QPushButton(QStringLiteral("删除选中"), listGroup);
	QPushButton* deleteSkyButton = new QPushButton(QStringLiteral("删除天空中选中的"), listGroup);
	QPushButton* clearManualButton = new QPushButton(QStringLiteral("清除全部星位标识"), listGroup);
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
		"也可以手动添加单个星位标识（输入坐标或在天空中点选），标注古代"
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

void HistoricalStarCatalogsDialog::updateCoordinateLabels()
{
	if (!manualSystemCombo)
		return;
	const QString system = manualSystemCombo->currentData().toString();
	const bool cn = (system == QStringLiteral("equatorial_cn"));
	const bool ecliptic = system.startsWith(QStringLiteral("ecliptic"));
	// 所在宿 only applies to 入宿度/去极度; hide the whole row otherwise.
	manualMansionLabel->setVisible(cn);
	manualMansionCombo->setVisible(cn);
	const CoordinateSystemInfo* info = coordinateSystemInfo(system);
	if (info)
	{
		manualXLabel->setText(QString::fromUtf8(info->xTitle) + QStringLiteral(":"));
		manualYLabel->setText(QString::fromUtf8(info->yTitle) + QStringLiteral(":"));
	}
	if (cn)
	{
		manualXEdit->setPlaceholderText(QStringLiteral("如 8.25（周天 365.25 度）"));
		manualYEdit->setPlaceholderText(QStringLiteral("如 59.5"));
	}
	else if (ecliptic)
	{
		manualXEdit->setPlaceholderText(QStringLiteral("如 123.45°"));
		manualYEdit->setPlaceholderText(QStringLiteral("如 +12°34'56\""));
	}
	else
	{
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
		setStatus(QStringLiteral("请先在列表中选中一个星位标识。"));
		return;
	}
	plugin->removeManualMarker(row);
}

void HistoricalStarCatalogsDialog::deleteSkySelectedManualMarker()
{
	if (!plugin->removeSelectedManualMarker())
		setStatus(QStringLiteral("天空中当前选中的不是星位标识。"));
}

void HistoricalStarCatalogsDialog::saveManualMarkers()
{
	if (plugin->manualMarkerCount() == 0)
	{
		setStatus(QStringLiteral("还没有星位标识可保存。"));
		return;
	}
	const QString startDir = plugin->userCatalogDirectory(true);
	QFileDialog fileDialog(&StelMainView::getInstance(), QStringLiteral("保存星位标识 JSON"),
	                       QDir(startDir).filePath(QStringLiteral("手动标星.json")),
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
	{
		refreshCatalogList();
		setStatus(QStringLiteral("已保存 %1 个星位标识到 %2，已列入用户自定义星表，可重新加载。")
		          .arg(plugin->manualMarkerCount()).arg(filePath));
	}
	else
		setStatus(error);
}

void HistoricalStarCatalogsDialog::setStatus(const QString& status)
{
	if (statusLabel)
		statusLabel->setText(status);
}
