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

#ifndef HISTORICALSTARCATALOGS_HPP
#define HISTORICALSTARCATALOGS_HPP

#include "HistoricalCatalogObject.hpp"
#include "StelObjectModule.hpp"
#include "StelTextureTypes.hpp"
#include "VecMath.hpp"

#include <QList>
#include <QSharedPointer>
#include <QString>
#include <QStringList>

class QSettings;
class StelButton;
class HistoricalStarCatalogsDialog;

typedef QSharedPointer<HistoricalCatalogObject> HistoricalCatalogObjectP;

//! @class HistoricalStarCatalogs
//! Historical star catalogues and coordinate visualisation.
//!
//! Loads JSON star catalogues (Chinese historical catalogues in the
//! traditional equatorial system of lunar mansions, 入宿度/去极度, as well
//! as Western historical catalogues) and plots their entries as markers
//! with name labels.  This is the stand-alone plug-in version of the
//! coordinate visualisation that used to live in the search dialog of the
//! chinese-skyculture-enhancement branch; see the plug-in README for the
//! data format.
class HistoricalStarCatalogs : public StelObjectModule
{
	Q_OBJECT
	Q_PROPERTY(bool dialogVisible READ isDialogVisible WRITE setDialogVisible NOTIFY dialogVisibleChanged)

public:
	HistoricalStarCatalogs();
	~HistoricalStarCatalogs() override;

	///////////////////////////////////////////////////////////////////////////
	// Methods defined in the StelModule class
	void init() override;
	void deinit() override;
	void draw(StelCore* core) override;
	double getCallOrder(StelModuleActionName actionName) const override;
	bool configureGui(bool show=true) override;

	///////////////////////////////////////////////////////////////////////////
	// Methods defined in the StelObjectModule class
	QList<StelObjectP> searchAround(const Vec3d& v, double limitFov, const StelCore* core) const override;
	StelObjectP searchByNameI18n(const QString& nameI18n) const override;
	StelObjectP searchByName(const QString& name) const override;
	StelObjectP searchByID(const QString& id) const override;
	QVector<QPair<QString,StelObjectP>> listAllObjects(bool inEnglish) const override;
	QString getName() const override { return QStringLiteral("Historical Star Catalogs"); }
	QString getStelObjectType() const override { return HistoricalCatalogObject::HISTORICALCATALOGOBJECT_TYPE; }

	//! Directory holding the bundled/user catalogues, or an empty string.
	//! Search order: user directory modules/HistoricalStarCatalogs/starcatalog,
	//! installation directory modules/HistoricalStarCatalogs/starcatalog,
	//! "starcatalog" next to the executable (layout of the original branch),
	//! and a few source-tree locations for development builds.
	QString catalogDirectory() const;

	//! Catalogue files offered in the dialog, as display paths of the form
	//! "starcatalog/<relative path>", in the order of _catalog_list.json
	//! when that file is present.
	QStringList catalogFiles() const;

	//! Absolute path for a display path returned by catalogFiles().
	QString resolveCatalogFile(const QString& displayPath) const;

	//! Load one catalogue JSON file and plot its entries.
	//! @return number of markers added (0 on error)
	int loadCatalogFile(const QString& filePath);

	int markerCount() const { return objects.size(); }
	bool isDialogVisible() const;

	//! Coordinate system used for catalogues that do not name one
	//! (keys as in the search dialog: equatorialJ2000, equatorial,
	//! horizontal, galactic, supergalactic, ecliptic, eclipticJ2000).
	QString fallbackCoordinateSystem() const { return fallbackCoordSystem; }

signals:
	void dialogVisibleChanged(bool visible);
	//! Emitted after markers were added or removed, with a status text.
	void markersChanged(const QString& status);

public slots:
	void setDialogVisible(bool visible);
	//! Remove all plotted catalogue markers.
	void clearMarkers();
	void setFallbackCoordinateSystem(const QString& key);

private:
	QList<HistoricalCatalogObjectP> objects;
	StelTextureSP texPointer;
	int fontSize;
	QString fallbackCoordSystem;
	QSettings* conf;

#ifndef NO_GUI
	HistoricalStarCatalogsDialog* dialog;
	StelButton* toolbarButton;
#endif

	void drawPointer(StelCore* core, class StelPainter& painter);
};

#include <QObject>
#include "StelPluginInterface.hpp"

//! This class is used by Qt to manage a plug-in interface
class HistoricalStarCatalogsStelPluginInterface : public QObject, public StelPluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID StelPluginInterface_iid)
	Q_INTERFACES(StelPluginInterface)
public:
	StelModule* getStelModule() const override;
	StelPluginInfo getPluginInfo() const override;
};

#endif // HISTORICALSTARCATALOGS_HPP
