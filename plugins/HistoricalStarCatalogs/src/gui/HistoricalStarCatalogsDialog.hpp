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

#ifndef HISTORICALSTARCATALOGSDIALOG_HPP
#define HISTORICALSTARCATALOGSDIALOG_HPP

#include "HistoricalStarCatalogs.hpp"
#include "StelDialog.hpp"

#include <QColor>
#include <QJsonDocument>

class QAbstractTableModel;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSortFilterProxyModel;
class QSpinBox;
class QTabWidget;
class QTableView;
class QTreeWidget;
class QTreeWidgetItem;
class QWidget;

//! Main window of the Historical Star Catalogs plug-in, laid out like the
//! bundled plug-ins' dialogs (title bar + tab widget):
//! - 星表: catalogue list (软件自带 / 用户自定义), batch loading, import;
//! - 星表编辑: visual editor for the selected catalogue file;
//! - 手动标星: add/delete single manual markers, save them as JSON;
//! - 关于: about page.
class HistoricalStarCatalogsDialog : public StelDialog
{
	Q_OBJECT

public:
	HistoricalStarCatalogsDialog(HistoricalStarCatalogs* plugin);
	~HistoricalStarCatalogsDialog() override;

public slots:
	void retranslate() override;

protected:
	void createDialogContent() override;

private slots:
	void refreshCatalogList();
	void loadSelected(bool clearFirst);
	void importCoordinateFile();
	void browseCoordinateFile();
	void openCatalogDirectory();
	void openUserCatalogDirectory();
	void openCatalogFile(QTreeWidgetItem* item);
	void openSelectedCatalogFile();
	void deleteSelectedUserCatalog();
	void editSelectedCatalog();
	void setStatus(const QString& status);

	void editorCatalogIndexChanged(int index);
	void editorInsertEntry(bool afterCurrent);
	void editorDeleteEntry();
	void editorSave(bool reloadAfter);
	void editorReload();

	void updateCoordinateLabels();
	void chooseColor();
	void addManualMarker();
	void togglePickMode(bool active);
	void onSkyPositionPicked(const Vec3d& posJ2000);
	void refreshManualList();
	void deleteSelectedManualMarker();
	void deleteSkySelectedManualMarker();
	void saveManualMarkers();

private:
	QWidget* createCatalogTab();
	QWidget* createEditorTab();
	QWidget* createManualTab();
	QWidget* createAboutTab();
	QList<QTreeWidgetItem*> selectedCatalogItems() const;
	bool editorLoadFile(const QString& filePath, bool userCatalog);
	void editorShowCatalog(int index);
	void updateEditorMansionColumn();
	QString editorCoordinateSystemKey() const;
	void editorApplyCatalogFields();
	bool editorValidate(QString* error, int* badRow);
	bool editorWriteFile(const QString& filePath, QString* error);
	ManualMarkerSpec manualSpecFromForm() const;
	void updateColorButton();

	HistoricalStarCatalogs* plugin;

	QTabWidget* tabs;

	// Catalogue tab
	QTreeWidget* catalogTree;
	QLineEdit* coordinateFileEdit;
	QComboBox* fallbackSystemCombo;
	QLabel* directoryLabel;

	// Editor tab
	QLabel* editorFileLabel;
	QComboBox* editorCatalogCombo;
	QLineEdit* editorIdEdit;
	QComboBox* editorSystemCombo;
	QLineEdit* editorEpochEdit;
	QCheckBox* editorUseEpochCheck;
	QCheckBox* editorShowCheck;
	QCheckBox* editorShowNamesCheck;
	QCheckBox* editorSearchCheck;
	QComboBox* editorDefaultIconCombo;
	QSpinBox* editorDefaultSizeSpin;
	QLineEdit* editorDefaultColorEdit;
	QLineEdit* editorDescriptionEdit;
	QLineEdit* editorSearchEdit;
	QTableView* editorTable;
	QAbstractTableModel* editorModel;
	QSortFilterProxyModel* editorProxy;
	QString editorFilePath;
	QJsonDocument editorDocument;
	int editorCurrentIndex = -1;
	bool editorUserCatalog = false;
	bool editorDirty = false;

	// Manual marker tab
	QLineEdit* manualNameEdit;
	QComboBox* manualSystemCombo;
	QLabel* manualXLabel;
	QLabel* manualYLabel;
	QLineEdit* manualXEdit;
	QLineEdit* manualYEdit;
	QComboBox* manualMansionCombo;
	QLabel* manualMansionLabel;
	QCheckBox* manualUseEpochCheck;
	QDoubleSpinBox* manualEpochSpin;
	QComboBox* manualIconCombo;
	QPushButton* manualColorButton;
	QColor manualColor;
	QSpinBox* manualSizeSpin;
	QCheckBox* manualShowNameCheck;
	QLineEdit* manualNoteEdit;
	QPushButton* pickButton;
	QListWidget* manualListWidget;

	QLabel* statusLabel;
};

#endif // HISTORICALSTARCATALOGSDIALOG_HPP
