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

#ifndef HISTORICALCATALOGOBJECT_HPP
#define HISTORICALCATALOGOBJECT_HPP

#include "StelObject.hpp"

#include <QString>
#include <QStringList>

class StelPainter;

//! One plotted entry of a historical star catalogue.
//!
//! The name is catalogue data, not user-interface text: it is always shown
//! verbatim, never translated and never split at spaces.  (Translating it
//! would turn e.g. "GC 25466" into a translation of "GC", and splitting it
//! would drop parts of designations such as "32 Cam 1".)
class HistoricalCatalogObject : public StelObject
{
public:
	static const QString HISTORICALCATALOGOBJECT_TYPE;

	//! @param name catalogue entry name, shown verbatim
	//! @param catalogId id of the catalogue the entry came from (may be empty)
	//! @param coordJ2000 J2000 equatorial position (unit vector)
	//! @param icon marker style: "cross", "circle" or "dot"
	//! @param color marker and label colour
	//! @param size marker radius in pixels
	//! @param showName whether the name label is drawn next to the marker
	//! @param searchable whether the entry takes part in name searches
	//!        (catalogue field "update_search_lists")
	//! @param extraInfo additional catalogue fields for the info panel
	//!        (mansion, identification, HIP numbers, note, ...)
	HistoricalCatalogObject(const QString& name,
	                        const QString& catalogId,
	                        const Vec3d& coordJ2000,
	                        const QString& icon,
	                        const Vec3f& color,
	                        float size,
	                        bool showName,
	                        bool searchable,
	                        const QStringList& extraInfo,
	                        bool manual = false);

	QString getType(void) const override { return HISTORICALCATALOGOBJECT_TYPE; }
	QString getObjectType(void) const override;
	QString getObjectTypeI18n(void) const override;
	QString getID(void) const override;
	float getSelectPriority(const StelCore* core) const override;
	QString getInfoString(const StelCore* core, const InfoStringGroup& flags) const override;
	Vec3f getInfoColor(void) const override;
	Vec3d getJ2000EquatorialPos(const StelCore* core) const override;
	float getVMagnitude(const StelCore* core) const override;
	QString getNameI18n(void) const override { return name; }
	QString getEnglishName(void) const override { return name; }

	bool isSearchable() const { return searchable; }
	bool isManual() const { return manual; }
	QString markerIcon() const { return icon; }
	Vec3f markerColor() const { return color; }
	void draw(StelCore* core, StelPainter* painter) const;

private:
	QString name;
	QString catalogId;
	Vec3d XYZ; // J2000 position
	QString icon;
	Vec3f color;
	float size;
	bool showName;
	bool searchable;
	bool manual;
	QStringList extraInfo;
};

#endif // HISTORICALCATALOGOBJECT_HPP
