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

#include "ChineseEras.hpp"
#include "StelFileMgr.hpp"
#include "StelTranslator.hpp"

#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QStringList>

namespace
{
QVector<ChineseEra> eraSegments;
bool eraSegmentsLoaded=false;
QVector<ChineseMonth> monthTable;
bool monthTableLoaded=false;

bool loadEraFile(const QString &fileName)
{
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly|QIODevice::Text))
		return false;
	QVector<ChineseEra> loaded;
	QTextStream in(&file);
#if QT_VERSION < QT_VERSION_CHECK(6,0,0)
	in.setCodec("UTF-8");
#endif
	while (!in.atEnd())
	{
		const QString line=in.readLine().trimmed();
		if (line.isEmpty() || line.startsWith('#'))
			continue;
		const QStringList fields=line.split('\t');
		if (fields.size()!=8)
			continue;
		ChineseEra era;
		era.polity=fields.at(0);
		era.ruler=fields.at(1);
		era.era=fields.at(2);
		era.firstLunarYear=fields.at(3).toInt();
		era.startEraYear=fields.at(4).toInt();
		era.endEraYear=fields.at(5).toInt();
		era.startJdn=fields.at(6).toInt();
		era.endJdn=fields.at(7).toInt();
		loaded.append(era);
	}
	if (loaded.isEmpty())
		return false;
	eraSegments=loaded;
	eraSegmentsLoaded=true;
	return true;
}
}

const QVector<ChineseEra>& chineseEras()
{
	if (!eraSegmentsLoaded)
	{
		eraSegmentsLoaded=true; // do not retry on every call
		QString fileName;
		try
		{
			fileName=StelFileMgr::findFile("modules/Calendars/chinese_eras.tsv");
		}
		catch (...)
		{
		}
		if (fileName.isEmpty() || !loadEraFile(fileName))
			qWarning() << "Calendars: could not load Chinese era data file modules/Calendars/chinese_eras.tsv";
	}
	return eraSegments;
}

bool chineseErasLoadFromFile(const QString &fileName)
{
	return loadEraFile(fileName);
}

QList<const ChineseEra*> chineseErasForJdn(int jdn)
{
	QList<const ChineseEra*> result;
	for (const ChineseEra &era : chineseEras())
	{
		if (era.startJdn<=jdn && jdn<=era.endJdn)
			result.append(&era);
	}
	return result;
}

int chineseEraYear(const ChineseEra &era, int lunarYear)
{
	return era.startEraYear + (lunarYear - era.firstLunarYear);
}

namespace
{
bool loadMonthFile(const QString &fileName)
{
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly|QIODevice::Text))
		return false;
	QVector<ChineseMonth> loaded;
	QTextStream in(&file);
#if QT_VERSION < QT_VERSION_CHECK(6,0,0)
	in.setCodec("UTF-8");
#endif
	while (!in.atEnd())
	{
		const QString line=in.readLine().trimmed();
		if (line.isEmpty() || line.startsWith('#'))
			continue;
		const QStringList fields=line.split('\t');
		if (fields.size()<7)
			continue;
		ChineseMonth month;
		month.segment=fields.at(0).toInt();
		month.eraYear=fields.at(1).toInt();
		month.month=fields.at(2).toInt();
		month.leapType=fields.at(3).toInt();
		month.monthName=fields.at(4);
		month.firstJdn=fields.at(5).toInt();
		month.days=fields.at(6).toInt();
		month.startDay=(fields.size()>7) ? fields.at(7).toInt() : 1;
		loaded.append(month);
	}
	if (loaded.isEmpty())
		return false;
	monthTable=loaded;
	monthTableLoaded=true;
	return true;
}
}

const QVector<ChineseMonth>& chineseMonths()
{
	if (!monthTableLoaded)
	{
		monthTableLoaded=true; // do not retry on every call
		QString fileName;
		try
		{
			fileName=StelFileMgr::findFile("modules/Calendars/chinese_months.tsv");
		}
		catch (...)
		{
		}
		if (fileName.isEmpty() || !loadMonthFile(fileName))
			qWarning() << "Calendars: could not load Chinese month data file modules/Calendars/chinese_months.tsv";
	}
	return monthTable;
}

bool chineseMonthsLoadFromFile(const QString &fileName)
{
	return loadMonthFile(fileName);
}

const ChineseMonth* chineseMonthForJdn(int segment, int jdn)
{
	for (const ChineseMonth &month : chineseMonths())
	{
		if (month.segment==segment && month.firstJdn<=jdn && jdn<month.firstJdn+month.days)
			return &month;
	}
	return nullptr;
}

const ChineseMonth* chineseMonthForDate(int segment, int eraYear, int month, bool leap)
{
	for (const ChineseMonth &entry : chineseMonths())
	{
		if (entry.segment==segment && entry.eraYear==eraYear && entry.month==month
				&& (leap ? entry.leapType!=0 : entry.leapType==0))
			return &entry;
	}
	return nullptr;
}

namespace
{
QString sexagenaryName(int stem, int branch)
{
	static const QString stems=QString::fromUtf8("甲乙丙丁戊己庚辛壬癸");
	static const QString branches=QString::fromUtf8("子丑寅卯辰巳午未申酉戌亥");
	static const QStringList elements={
		qc_("Tree, male", "Chinese calendar, celestial stem element"),
		qc_("Tree, female", "Chinese calendar, celestial stem element"),
		qc_("Fire, male", "Chinese calendar, celestial stem element"),
		qc_("Fire, female", "Chinese calendar, celestial stem element"),
		qc_("Earth, male", "Chinese calendar, celestial stem element"),
		qc_("Earth, female", "Chinese calendar, celestial stem element"),
		qc_("Metal, male", "Chinese calendar, celestial stem element"),
		qc_("Metal, female", "Chinese calendar, celestial stem element"),
		qc_("Water, male", "Chinese calendar, celestial stem element"),
		qc_("Water, female", "Chinese calendar, celestial stem element")};
	static const QStringList animals={
		qc_("Rat", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Ox", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Tiger", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Hare", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Dragon", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Snake", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Horse", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Sheep", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Monkey", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Fowl", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Dog", "Chinese calendar, terrestrial branch animal totem"),
		qc_("Pig", "Chinese calendar, terrestrial branch animal totem")};
	return QString("%1%2 (%3, %4)").arg(stems.at(stem), branches.at(branch),
		elements.at(stem), animals.at(branch));
}
int amod60(int n) { const int r=n%60; return r<0 ? r+60 : r; }
}

QString chineseHistoricalDateString(int jdn, int lunarYear, int astroMonth, int astroDay, bool astroLeap)
{
	static const QStringList monthNames={QString::fromUtf8("正"), QString::fromUtf8("二"),
		QString::fromUtf8("三"), QString::fromUtf8("四"), QString::fromUtf8("五"),
		QString::fromUtf8("六"), QString::fromUtf8("七"), QString::fromUtf8("八"),
		QString::fromUtf8("九"), QString::fromUtf8("十"), QString::fromUtf8("十一"),
		QString::fromUtf8("十二")};
	QStringList eraStrings;
	for (const ChineseEra *era : chineseErasForJdn(jdn))
	{
		const int segment=int(era-chineseEras().constData());
		const ChineseMonth *month=chineseMonthForJdn(segment, jdn);
		QString text;
		if (era->era==QString::fromUtf8("（无年号）"))
			text=QString("%1 · %2").arg(era->polity, era->ruler);
		else
			text=QString("%1 · %2").arg(era->polity, era->era);
		if (month)
			text+=QString::fromUtf8(" %1年%2月%3日").arg(month->eraYear).arg(month->monthName).arg(month->startDay+jdn-month->firstJdn);
		else if (astroMonth>=1 && astroMonth<=12 && astroDay>=1)
			// Regnal-year segment without a month table (Zhou/Qin):
			// month and day are astronomical reverse computation.
			text+=QString::fromUtf8(" %1年%2%3月%4日").arg(chineseEraYear(*era, lunarYear))
				.arg(astroLeap ? QString::fromUtf8("闰") : QString())
				.arg(monthNames.at(astroMonth-1)).arg(astroDay);
		else
			text+=QString(" %1").arg(chineseEraYear(*era, lunarYear));
		eraStrings << text;
	}
	return eraStrings.join(QString::fromUtf8("；"));
}

QString chineseHistoricalInfoString(int jdn, int lunarYear, int astroMonth, int astroDay, bool astroLeap)
{
	const QStringList dates=chineseHistoricalDateString(jdn, lunarYear, astroMonth, astroDay, astroLeap)
		.split(QString::fromUtf8("；"));
	QStringList names;
	for (const ChineseEra *era : chineseErasForJdn(jdn))
	{
		const int segment=int(era-chineseEras().constData());
		const ChineseMonth *month=chineseMonthForJdn(segment, jdn);
		const int segLunarYear=month ? era->firstLunarYear+(month->eraYear-era->startEraYear) : lunarYear;
		const int yearIndex=amod60(segLunarYear-4);
		int monthNumber=month ? month->month : astroMonth;
		if (monthNumber==-1) monthNumber=12;
		if (monthNumber==-2) monthNumber=1;
		const int monthStem=((yearIndex%10%5)*2+2+(monthNumber-1))%10;
		const int monthBranch=(monthNumber+1)%12;
		const int dayIndex=amod60(jdn+49);
		names << QString("%1 %2 %3").arg(sexagenaryName(yearIndex%10, yearIndex%12),
			sexagenaryName(monthStem, monthBranch),
			sexagenaryName(dayIndex%10, dayIndex%12));
	}
	if (dates.isEmpty() || dates.size()!=names.size())
		return dates.join(QString::fromUtf8("；"));
	QStringList uniqueNames=names;
	uniqueNames.removeDuplicates();
	if (uniqueNames.size()<=1)
		return QString("%1 %2").arg(dates.join(QString::fromUtf8("；<br/>")), uniqueNames.join(QString()));
	QStringList lines;
	for (int i=0; i<dates.size(); i++)
		lines << QString("%1 %2").arg(dates.at(i), names.at(i));
	return lines.join(QString::fromUtf8("；<br/>"));
}

int chineseEraTableFirstJdn()
{
	int first=0;
	for (const ChineseEra &era : chineseEras())
		if (!first || era.startJdn<first)
			first=era.startJdn;
	return first;
}
