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

#endif
