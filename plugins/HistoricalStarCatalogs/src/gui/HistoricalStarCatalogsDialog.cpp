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
#include "StelTranslator.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDesktopServices>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QStringListModel>
#include <QUrl>
#include <QVBoxLayout>

HistoricalStarCatalogsDialog::HistoricalStarCatalogsDialog(HistoricalStarCatalogs* plugin_)
	: StelDialog("HistoricalStarCatalogsDialog")
	, plugin(plugin_)
	, catalogModel(Q_NULLPTR)
	, catalogListView(Q_NULLPTR)
	, coordinateFileEdit(Q_NULLPTR)
	, fallbackSystemCombo(Q_NULLPTR)
	, statusLabel(Q_NULLPTR)
	, directoryLabel(Q_NULLPTR)
{
}

HistoricalStarCatalogsDialog::~HistoricalStarCatalogsDialog()
{
}

void HistoricalStarCatalogsDialog::retranslate()
{
	// Labels are set in createDialogContent(); the catalogue names are
	// data and are never translated.
}

void HistoricalStarCatalogsDialog::createDialogContent()
{
	QVBoxLayout* mainLayout = new QVBoxLayout(dialog);

	TitleBar* titleBar = new TitleBar(dialog);
	titleBar->setTitle(q_("Historical Star Catalogs"));
	mainLayout->addWidget(titleBar);
	connect(titleBar, &TitleBar::closeClicked, this, &StelDialog::close);
	connect(titleBar, &TitleBar::movedTo, this, &StelDialog::handleMovedTo);

	directoryLabel = new QLabel(dialog);
	directoryLabel->setWordWrap(true);
	mainLayout->addWidget(directoryLabel);

	catalogModel = new QStringListModel(this);
	catalogListView = new QListView(dialog);
	catalogListView->setModel(catalogModel);
	catalogListView->setSelectionMode(QAbstractItemView::ExtendedSelection);
	catalogListView->setSelectionBehavior(QAbstractItemView::SelectItems);
	catalogListView->setToolTip(q_("Double-click a catalogue to open its JSON file"));
	mainLayout->addWidget(catalogListView, 1);
	connect(catalogListView, &QListView::doubleClicked,
	        this, &HistoricalStarCatalogsDialog::openCatalogFile);

	QHBoxLayout* selectionLayout = new QHBoxLayout();
	QPushButton* selectAllButton = new QPushButton(q_("Select all"), dialog);
	QPushButton* deselectAllButton = new QPushButton(q_("Deselect all"), dialog);
	QPushButton* refreshButton = new QPushButton(q_("Refresh list"), dialog);
	selectionLayout->addWidget(selectAllButton);
	selectionLayout->addWidget(deselectAllButton);
	selectionLayout->addWidget(refreshButton);
	mainLayout->addLayout(selectionLayout);
	connect(selectAllButton, &QPushButton::clicked, catalogListView, &QListView::selectAll);
	connect(deselectAllButton, &QPushButton::clicked, catalogListView, &QListView::clearSelection);
	connect(refreshButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::refreshCatalogList);

	QHBoxLayout* loadLayout = new QHBoxLayout();
	QPushButton* clearButton = new QPushButton(QStringLiteral("清屏"), dialog);
	clearButton->setToolTip(q_("Remove all plotted catalogue markers"));
	QPushButton* loadClearButton = new QPushButton(QStringLiteral("清屏并加载选中文件"), dialog);
	QPushButton* loadButton = new QPushButton(QStringLiteral("加载选中文件"), dialog);
	loadLayout->addWidget(clearButton);
	loadLayout->addWidget(loadClearButton);
	loadLayout->addWidget(loadButton);
	mainLayout->addLayout(loadLayout);
	connect(clearButton, &QPushButton::clicked, plugin, &HistoricalStarCatalogs::clearMarkers);
	connect(loadClearButton, &QPushButton::clicked, this, [this](){ loadSelected(true); });
	connect(loadButton, &QPushButton::clicked, this, [this](){ loadSelected(false); });

	// Import of an arbitrary coordinate JSON file.
	QHBoxLayout* importLayout = new QHBoxLayout();
	coordinateFileEdit = new QLineEdit(dialog);
	coordinateFileEdit->setPlaceholderText(q_("Coordinate data file (.json)"));
	QPushButton* browseButton = new QPushButton(q_("Browse..."), dialog);
	QPushButton* importButton = new QPushButton(QStringLiteral("加载座标数据"), dialog);
	importLayout->addWidget(coordinateFileEdit, 1);
	importLayout->addWidget(browseButton);
	importLayout->addWidget(importButton);
	mainLayout->addLayout(importLayout);
	connect(browseButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::browseCoordinateFile);
	connect(importButton, &QPushButton::clicked,
	        this, &HistoricalStarCatalogsDialog::importCoordinateFile);

	// Coordinate system for catalogues that do not name one.  This used
	// to be the search dialog's current coordinate system.
	QHBoxLayout* fallbackLayout = new QHBoxLayout();
	fallbackLayout->addWidget(new QLabel(q_("Fallback coordinate system:"), dialog));
	fallbackSystemCombo = new QComboBox(dialog);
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
	mainLayout->addLayout(fallbackLayout);
	connect(fallbackSystemCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
	        [this](int index){
		        plugin->setFallbackCoordinateSystem(fallbackSystemCombo->itemData(index).toString());
	        });

	statusLabel = new QLabel(dialog);
	statusLabel->setWordWrap(true);
	mainLayout->addWidget(statusLabel);
	connect(plugin, &HistoricalStarCatalogs::markersChanged,
	        this, &HistoricalStarCatalogsDialog::setStatus);

	refreshCatalogList();
	setStatus(q_("%1 catalogue markers plotted.").arg(plugin->markerCount()));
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
	const QString filePath = QFileDialog::getOpenFileName(
		dialog, q_("Select coordinate data file"), QString(),
		q_("JSON files (*.json)"));
	if (!filePath.isEmpty())
		coordinateFileEdit->setText(filePath);
}

void HistoricalStarCatalogsDialog::importCoordinateFile()
{
	const QString filePath = coordinateFileEdit->text().trimmed();
	if (filePath.isEmpty())
	{
		setStatus(q_("No coordinate data file given."));
		return;
	}
	plugin->loadCatalogFile(filePath);
	refreshCatalogList();
}

void HistoricalStarCatalogsDialog::openCatalogFile(const QModelIndex& index)
{
	const QString filePath = plugin->resolveCatalogFile(index.data().toString());
	if (filePath.isEmpty())
		setStatus(q_("File not found: %1").arg(index.data().toString()));
	else
		QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
}

void HistoricalStarCatalogsDialog::setStatus(const QString& status)
{
	if (statusLabel)
		statusLabel->setText(status);
}
