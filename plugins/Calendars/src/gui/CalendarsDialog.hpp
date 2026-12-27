/*
 * Calendars plug-in for Stellarium
 *
 * Copyright (C) 2020 Georg Zotti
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
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef CALENDARSDIALOG_HPP
#define CALENDARSDIALOG_HPP

#include "StelDialog.hpp"
#include "Calendars.hpp"

#include <QString>

class Ui_calendarsDialog;

//! Main window of the Calendars plug-in.
//! @ingroup calendars
class CalendarsDialog : public StelDialog
{
	Q_OBJECT

public:
	CalendarsDialog();
	~CalendarsDialog() override;

public slots:
	void retranslate() override;

protected:
	void createDialogContent() override;

private:
	Ui_calendarsDialog* ui;
	Calendars* cal;

	void setAboutHtml();

private slots:
	// populate the respective GUI elements when calendars change. It is possible to even retrieve sender address (?) to possibly call particular other functions.
	void populateGregorianParts(QVector<int> parts);
	void populateJulianParts(QVector<int> parts);
	void populateRevisedJulianParts(QVector<int> parts);
	void populateByzantineParts(QVector<int> parts);
	void populateISOParts(QVector<int> parts);
	void populateMayaLongCountParts(QVector<int> parts);
	void populateMayaHaabParts(QVector<int> parts);
	void populateMayaTzolkinParts(QVector<int> parts);
	void populateAztecXihuitlParts(QVector<int> parts);
	void populateAztecTonalpohualliParts(QVector<int> parts);
	void populateChineseParts(QVector<int> parts);

	// handle changes in the editable fields. One method per calendar.
	void julianChanged();
	void revisedJulianChanged();
	void byzantineChanged();
	void gregorianChanged();
	void isoChanged();
	void mayaLongCountChanged();
	void mayaHaabChanged();
	void mayaTzolkinChanged();
	void aztecXihuitlChanged();
	void aztecTonalpohualliChanged();
	void chineseChanged();

	// step the Chinese calendar by one month or year, keeping the day of month where possible
	void stepChineseMonth(int step);
	void stepChineseYear(int step);
	void chineseEraSelectionChanged(int index);
	void chineseEraGo();
	// Fill the era month selector with the months the selected era
	// year actually has in that regime's historical calendar.
	void rebuildChineseEraMonths(int segment, int eraYear, int selectJdn=-1);

	void resetCalendarsSettings();

private:
	// JDN the era selector was last synced to. populateChineseParts()
	// runs on every frame while time flows; syncing the era controls
	// every time would overwrite the user's selection before they can
	// press Set year, so sync only when the displayed day changes.
	int chineseEraSyncedJdn=0;
	// Merged Chinese tab: by default dates from 221 BCE show the
	// historical calendar; this toggle forces the astronomical
	// proleptic calendar for all dates.
	bool chineseForceAstronomical=false;
	bool chineseHistoricalMode=false;
};

#endif /* CALENDARSDIALOG_HPP */
