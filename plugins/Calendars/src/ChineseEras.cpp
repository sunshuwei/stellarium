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
		if (fields.size()!=7)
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

QString chineseHistoricalDateString(int jdn, int lunarYear)
{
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
		else
			text+=QString(" %1").arg(chineseEraYear(*era, lunarYear));
		eraStrings << text;
	}
	return eraStrings.join(QString::fromUtf8("；"));
}

int chineseEraTableFirstJdn()
{
	int first=0;
	for (const ChineseEra &era : chineseEras())
		if (!first || era.startJdn<first)
			first=era.startJdn;
	return first;
}
