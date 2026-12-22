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

#include "StelDialog.hpp"

class QComboBox;
class QLabel;
class QLineEdit;
class QListView;
class QStringListModel;
class HistoricalStarCatalogs;

//! Main window of the Historical Star Catalogs plug-in: catalogue list,
//! batch loading and import of arbitrary coordinate JSON files.  This is
//! the former star-catalogue tab of the search dialog, as a plug-in dialog.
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
	void openCatalogFile(const QModelIndex& index);
	void setStatus(const QString& status);

private:
	HistoricalStarCatalogs* plugin;
	QStringListModel* catalogModel;
	QListView* catalogListView;
	QLineEdit* coordinateFileEdit;
	QComboBox* fallbackSystemCombo;
	QLabel* statusLabel;
	QLabel* directoryLabel;
};

#endif // HISTORICALSTARCATALOGSDIALOG_HPP
