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

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListView;
class QListWidget;
class QPushButton;
class QSpinBox;
class QStringListModel;
class QWidget;

//! Main window of the Historical Star Catalogs plug-in, laid out like the
//! bundled plug-ins' dialogs (title bar + tab widget):
//! - 星表: catalogue list, batch loading, import of coordinate JSON;
//! - 手工标识: add/delete single manual markers, save them as JSON;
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
	void openCatalogFile(const QModelIndex& index);
	void openSelectedCatalogFile();
	void setStatus(const QString& status);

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
	QWidget* createManualTab();
	QWidget* createAboutTab();
	ManualMarkerSpec manualSpecFromForm() const;
	void updateColorButton();

	HistoricalStarCatalogs* plugin;

	// Catalogue tab
	QStringListModel* catalogModel;
	QListView* catalogListView;
	QLineEdit* coordinateFileEdit;
	QComboBox* fallbackSystemCombo;
	QLabel* directoryLabel;

	// Manual marker tab
	QLineEdit* manualNameEdit;
	QComboBox* manualSystemCombo;
	QLabel* manualXLabel;
	QLabel* manualYLabel;
	QLineEdit* manualXEdit;
	QLineEdit* manualYEdit;
	QComboBox* manualMansionCombo;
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
