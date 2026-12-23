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

#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QSharedPointer>
#include <QString>
#include <QStringList>

class QSettings;
class StelButton;
class HistoricalStarCatalogsDialog;

typedef QSharedPointer<HistoricalCatalogObject> HistoricalCatalogObjectP;

//! Description of one manually added marker (手动标星), as entered in the
//! dialog.  The same fields are written to / read from the JSON files the
//! plug-in saves, so a saved file reloads through loadCatalogFile().
struct ManualMarkerSpec
{
	QString name;              //!< ancient / folk star name, shown verbatim
	//! equatorialJ2000, equatorial, eclipticJ2000, ecliptic or equatorial_cn
	QString coordinateSystem = QStringLiteral("equatorialJ2000");
	QString x;                 //!< RA / ecliptic longitude / 入宿度
	QString y;                 //!< Dec / ecliptic latitude / 去极度
	QString mansion;           //!< 二十八宿, only for equatorial_cn
	double epochYear = 2000.0; //!< year the coordinates refer to
	bool useEpoch = false;     //!< convert at epochYear instead of current time
	QString icon = QStringLiteral("cross"); //!< cross, circle or dot
	QString color = QStringLiteral("19ff19"); //!< rrggbb
	int size = 4;              //!< 0-7, larger means a smaller marker
	bool showName = true;
	QString note;
};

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
	void handleMouseClicks(class QMouseEvent* event) override;
	void handleKeys(class QKeyEvent* event) override;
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

	//! One catalogue file offered in the dialog.
	struct CatalogFileInfo
	{
		QString displayName; //!< file name shown in the list
		QString filePath;    //!< absolute path
		bool userCatalog = false; //!< true: 用户自定义, false: 软件自带
	};
	//! Bundled catalogues (软件自带, _catalog_list.json order) followed by
	//! user catalogues (用户自定义, sorted by file name).
	QList<CatalogFileInfo> catalogFileInfos() const;
	//! Directory for user catalogues:
	//! <user dir>/modules/HistoricalStarCatalogs/usercatalogs
	QString userCatalogDirectory(bool create = false) const;
	//! Copy an external JSON file into the user catalogue directory.
	//! Returns the destination path, or empty on error.
	QString importUserCatalog(const QString& sourcePath, QString* error = Q_NULLPTR);
	//! Delete a file inside the user catalogue directory (bundled
	//! catalogues can never be deleted through this).
	bool deleteUserCatalog(const QString& filePath, QString* error = Q_NULLPTR);

	//! Load one catalogue JSON file and plot its entries.
	//! @return number of markers added (0 on error)
	int loadCatalogFile(const QString& filePath);

	int markerCount() const { return objects.size(); }
	int catalogMarkerCount() const;
	int manualMarkerCount() const { return manualObjects.size(); }
	bool isDialogVisible() const;

	//! Names of the twenty-eight lunar mansions, in order.
	static QStringList mansionNames();

	//! Add one manually entered marker.  On failure returns false and
	//! sets @p error to a user-visible explanation.
	bool addManualMarker(const ManualMarkerSpec& spec, QString* error = Q_NULLPTR);
	//! Add a manual marker at a J2000 position picked in the sky.
	bool addManualMarkerAtJ2000(const ManualMarkerSpec& spec, const Vec3d& posJ2000,
	                            QString* error = Q_NULLPTR);
	//! Display lines for the manual markers, in insertion order.
	QStringList manualMarkerDescriptions() const;
	//! Remove the manual marker at @p index (insertion order).
	bool removeManualMarker(int index);
	//! Remove the currently selected object if it is a manual marker.
	bool removeSelectedManualMarker();
	//! Save all manual markers as a catalogue JSON file that
	//! loadCatalogFile() can read back.
	bool saveManualMarkers(const QString& filePath, QString* error = Q_NULLPTR) const;

	bool isPickMode() const { return pickMode; }

	//! Coordinate system used for catalogues that do not name one
	//! (keys as in the search dialog: equatorialJ2000, equatorial,
	//! horizontal, galactic, supergalactic, ecliptic, eclipticJ2000).
	QString fallbackCoordinateSystem() const { return fallbackCoordSystem; }

signals:
	void dialogVisibleChanged(bool visible);
	//! Emitted after markers were added or removed, with a status text.
	void markersChanged(const QString& status);
	//! Emitted after the manual marker list changed.
	void manualMarkersChanged();
	void pickModeChanged(bool active);
	//! A sky position (J2000) was clicked in pick mode.
	void skyPositionPicked(const Vec3d& posJ2000);

public slots:
	void setDialogVisible(bool visible);
	//! Remove plotted catalogue markers (manual markers are kept).
	void clearMarkers();
	//! Remove all manual markers (catalogue markers are kept).
	void clearManualMarkers();
	void setFallbackCoordinateSystem(const QString& key);
	//! Enter/leave click-to-add mode.  In pick mode the next left click
	//! in the sky emits skyPositionPicked(); right click or Esc cancels.
	void setPickMode(bool active);

private:
	QList<HistoricalCatalogObjectP> objects;
	QList<HistoricalCatalogObjectP> manualObjects;
	QMap<HistoricalCatalogObject*, ManualMarkerSpec> manualSpecs;
	bool pickMode = false;
	StelTextureSP texPointer;
	int fontSize;
	QString fallbackCoordSystem;
	QSettings* conf;

#ifndef NO_GUI
	HistoricalStarCatalogsDialog* dialog;
	StelButton* toolbarButton;
#endif

	void drawPointer(StelCore* core, class StelPainter& painter);
	bool addManualMarkerInternal(const ManualMarkerSpec& spec, const Vec3d& posJ2000,
	                             QString* error);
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
