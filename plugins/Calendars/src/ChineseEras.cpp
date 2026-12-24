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

namespace
{
QVector<ChineseEra> eraSegments;
bool eraSegmentsLoaded=false;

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
