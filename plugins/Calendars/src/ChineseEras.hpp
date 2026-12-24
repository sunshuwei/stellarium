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

//! @struct ChineseEra
//! @brief One segment of a Chinese reign era (nianhao) or, before era names
//! existed, of a ruler's regnal years.
//! @ingroup calendars
//!
//! Segments are split at ruler changes, so the same era name can appear in
//! several consecutive segments, and parallel regimes produce overlapping
//! segments. Dates are Julian Day Numbers of the segment's first and last
//! day in the historical calendar. firstLunarYear is the astronomical year
//! number (year 0 = 1 B.C.) of the Gregorian year in which the Chinese New
//! Year of era year startEraYear fell, so era year n corresponds to the
//! Chinese year beginning in firstLunarYear + (n - startEraYear).
//!
//! Era data adapted from the Dharma Drum Buddhist College (DDBC) Time
//! Authority Database, 2012-02 release, via the ChineseEraConverter
//! project (https://github.com/rosemori/ChineseEraConverter), distributed
//! under the Creative Commons Attribution-ShareAlike 3.0 Unported License
//! (https://creativecommons.org/licenses/by-sa/3.0/). Source:
//! https://authority.dila.edu.tw/docs/open_content/
struct ChineseEra
{
	const char *polity;	//!< regime, e.g. 唐
	const char *ruler;	//!< ruler, e.g. 太宗
	const char *era;	//!< era name, e.g. 贞观; （无年号） for regnal years
	int firstLunarYear;	//!< astronomical year of startEraYear's Chinese New Year
	int startEraYear;	//!< first era year of this segment
	int endEraYear;		//!< last era year of this segment
	int startJdn;		//!< Julian Day Number of the segment's first day
	int endJdn;		//!< Julian Day Number of the segment's last day
};

extern const ChineseEra chineseEras[];
extern const int chineseErasCount;

//! All era segments covering the given Julian Day Number (parallel regimes
//! and mid-year era changes can yield several).
QList<const ChineseEra*> chineseErasForJdn(int jdn);

//! Era year number for a Chinese year beginning in the given astronomical
//! Gregorian year, within this segment.
int chineseEraYear(const ChineseEra &era, int lunarYear);

#endif
