/*
 * Copyright (C) 2026 Stellarium contributors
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

#ifndef CHINESEERAS_HPP
#define CHINESEERAS_HPP

#include <QList>
#include <QString>
#include <QVector>

//! @struct ChineseEra
//! One reign-era segment of the Chinese era table.
struct ChineseEra
{
	QString polity;		//!< regime, e.g. 唐
	QString ruler;		//!< ruler, e.g. 太宗
	QString era;		//!< era name, e.g. 贞观; （无年号） for regnal years
	int firstLunarYear;	//!< astronomical year of startEraYear's Chinese New Year
	int startEraYear;	//!< first era year of this segment
	int endEraYear;		//!< last era year of this segment
	int startJdn;		//!< Julian Day Number of the segment's first day
	int endJdn;		//!< Julian Day Number of the segment's last day
};

//! All era segments, loaded on first use from the data file
//! modules/Calendars/chinese_eras.tsv. Empty if the file cannot be found.
const QVector<ChineseEra>& chineseEras();

//! Load era segments from a specific file (used by tests). Returns success.
bool chineseErasLoadFromFile(const QString &fileName);

//! All era segments covering the given Julian Day Number (parallel regimes
//! and mid-year era changes can yield several).
QList<const ChineseEra*> chineseErasForJdn(int jdn);

//! Era year number for a Chinese year beginning in the given astronomical
//! Gregorian year, within this segment.
int chineseEraYear(const ChineseEra &era, int lunarYear);

//! @struct ChineseMonth
//! One month of the historical Chinese calendar within an era segment.
struct ChineseMonth
{
	int segment;    //!< row index into chineseEras()
	int eraYear;    //!< year number within the era segment
	int month;      //!< month number (1..12; special values in some periods)
	int leapType;   //!< 0 normal, 1 leap month, 2 intercalary ninth month
	QString monthName; //!< e.g. 正, 闰六, 后九
	int firstJdn;   //!< Julian Day Number of the month's first day
	int days;       //!< days of this month within the segment
	int startDay;   //!< day-of-month of firstJdn (not 1 when an era change splits the month)
};

//! All historical months, loaded on first use from the data file
//! modules/Calendars/chinese_months.tsv. Empty if the file cannot be found.
const QVector<ChineseMonth>& chineseMonths();

//! Load historical months from a specific file (used by tests).
bool chineseMonthsLoadFromFile(const QString &fileName);

//! Historical month of the given era segment covering the Julian Day
//! Number, or nullptr if the segment's calendar does not cover it.
const ChineseMonth* chineseMonthForJdn(int segment, int jdn);

//! Historical month of the given era segment for an era year and month
//! number; leap selects the leap month of that number. nullptr if absent.
const ChineseMonth* chineseMonthForDate(int segment, int eraYear, int month, bool leap);


//! Historical date string for a Julian Day Number, e.g.
//! "唐 · 贞观 3年正月十五日"; parallel regimes are joined by "；".
//! lunarYear (astronomical year of the current Chinese New Year) is only
//! used when the month table does not cover the date. Empty if no era
//! segment covers the date.
QString chineseHistoricalDateString(int jdn, int lunarYear, int astroMonth=0, int astroDay=0, bool astroLeap=false);

//! Historical date with year/month/day sexagenary names for the info
//! panel. Regimes whose names agree are combined; regimes whose names
//! differ are listed separately.
QString chineseHistoricalInfoString(int jdn, int lunarYear, int astroMonth, int astroDay, bool astroLeap);

//! First JDN covered by the era table (221 B.C.); earlier dates used
//! regnal years, which the table does not yet include. 0 if unloaded.
int chineseEraTableFirstJdn();

#endif
