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

#include "HistoricalCatalogObject.hpp"

#include "StelCore.hpp"
#include "StelPainter.hpp"
#include "StelProjector.hpp"
#include "StelTranslator.hpp"

const QString HistoricalCatalogObject::HISTORICALCATALOGOBJECT_TYPE = QStringLiteral("HistoricalCatalogObject");

HistoricalCatalogObject::HistoricalCatalogObject(const QString& name_,
                                                 const QString& catalogId_,
                                                 const Vec3d& coordJ2000,
                                                 const QString& icon_,
                                                 const Vec3f& color_,
                                                 float size_,
                                                 bool showName_,
                                                 bool searchable_,
                                                 const QStringList& extraInfo_,
                                                 bool manual_)
	: name(name_)
	, catalogId(catalogId_)
	, XYZ(coordJ2000)
	, icon(icon_)
	, color(color_)
	, size(size_)
	, showName(showName_)
	, searchable(searchable_)
	, manual(manual_)
	, extraInfo(extraInfo_)
{
	XYZ.normalize();
}

QString HistoricalCatalogObject::getObjectType(void) const
{
	return manual ? N_("manual marker") : N_("historical star catalogue entry");
}

QString HistoricalCatalogObject::getObjectTypeI18n(void) const
{
	return q_(getObjectType());
}

QString HistoricalCatalogObject::getID(void) const
{
	// Entry names are not unique across (or even within) catalogues, so the
	// catalogue id is part of the object id when it is known.
	if (catalogId.isEmpty())
		return name;
	return catalogId + QStringLiteral("/") + name;
}

float HistoricalCatalogObject::getSelectPriority(const StelCore* core) const
{
	Q_UNUSED(core)
	// Same default priority the custom markers use
	// (config key "gui/custom_marker_priority", default -2).
	return -2.f;
}

QString HistoricalCatalogObject::getInfoString(const StelCore* core, const InfoStringGroup& flags) const
{
	QString str;
	QTextStream oss(&str);

	if (flags & Name)
		oss << "<h2>" << getNameI18n() << "</h2>";

	if (flags & ObjectType)
		oss << QString("%1: <b>%2</b>").arg(q_("Type"), getObjectTypeI18n()) << "<br />";

	if ((flags & Extra) && !catalogId.isEmpty())
		oss << QString("%1: <b>%2</b>").arg(q_("Catalogue"), catalogId.toHtmlEscaped()) << "<br />";

	if (flags & Extra)
	{
		for (const QString& line : extraInfo)
			oss << line.toHtmlEscaped() << "<br />";
	}

	// Ra/Dec etc.
	oss << getCommonInfoString(core, flags);
	oss << getSolarLunarInfoString(core, flags);
	postProcessInfoString(str, flags);
	return str;
}

Vec3f HistoricalCatalogObject::getInfoColor(void) const
{
	return Vec3f(1.f, 1.f, 1.f);
}

Vec3d HistoricalCatalogObject::getJ2000EquatorialPos(const StelCore* core) const
{
	Q_UNUSED(core)
	// Catalogue positions are plotted exactly as recorded, without aberration.
	return XYZ;
}

float HistoricalCatalogObject::getVMagnitude(const StelCore* core) const
{
	Q_UNUSED(core)
	return 3.f;
}

void HistoricalCatalogObject::draw(StelCore* core, StelPainter* painter) const
{
	Vec3d pos;
	if (!(painter->getProjector()->projectCheck(getJ2000EquatorialPos(core), pos)))
		return;

	const float x = static_cast<float>(pos[0]);
	const float y = static_cast<float>(pos[1]);

	painter->setBlending(true, GL_ONE, GL_ONE);
	painter->setColor(color, 1.f);

	// The original implementation drew cross/circle/dot sprite textures.
	// Those textures are not part of upstream Stellarium, so the markers
	// are drawn with lines instead; the size mapping is unchanged.
	if (icon == QStringLiteral("circle"))
	{
		painter->drawCircle(x, y, size);
	}
	else if (icon == QStringLiteral("dot"))
	{
		painter->drawCircle(x, y, size);
		painter->drawPoint2d(x, y);
	}
	else // "cross"
	{
		painter->drawLine2d(x - size, y, x + size, y);
		painter->drawLine2d(x, y - size, x, y + size);
	}

	if (showName)
	{
		const float shift = size + 2.f;
		painter->drawText(x, y, getNameI18n(), 0, shift, shift, false);
	}
}
