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

#include "HistoricalStarCatalogs.hpp"

#ifndef NO_GUI
#include "HistoricalStarCatalogsDialog.hpp"
#endif

#include "Planet.hpp"
#include "StarMgr.hpp"
#include "StelApp.hpp"
#include "StelCore.hpp"
#include "StelFileMgr.hpp"
#include "StelGui.hpp"
#include "StelGuiItems.hpp"
#include "StelModuleMgr.hpp"
#include "StelObjectMgr.hpp"
#include "StelPainter.hpp"
#include "StelProjector.hpp"
#include "StelTextureMgr.hpp"
#include "StelTranslator.hpp"
#include "StelUtils.hpp"
#include "SolarSystem.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QPixmap>
#include <QRegularExpression>
#include <QSettings>
#include <QValidator>

#include <cmath>

StelModule* HistoricalStarCatalogsStelPluginInterface::getStelModule() const
{
	return new HistoricalStarCatalogs();
}

StelPluginInfo HistoricalStarCatalogsStelPluginInterface::getPluginInfo() const
{
	StelPluginInfo info;
	info.id = "HistoricalStarCatalogs";
	info.displayedName = N_("Historical Star Catalogs");
	info.authors = "Kwantsin (观津邀月)";
	info.contact = STELLARIUM_DEV_URL;
	info.description = N_("Plots historical star catalogues (Chinese catalogues in the traditional "
	                      "equatorial system of lunar mansions, and Western historical catalogues) "
	                      "from JSON data files as markers with name labels.");
	info.version = HISTORICALSTARCATALOGS_PLUGIN_VERSION;
	info.license = HISTORICALSTARCATALOGS_PLUGIN_LICENSE;
	return info;
}

HistoricalStarCatalogs::HistoricalStarCatalogs()
	: fontSize(16)
	, conf(Q_NULLPTR)
#ifndef NO_GUI
	, dialog(Q_NULLPTR)
	, toolbarButton(Q_NULLPTR)
#endif
{
	setObjectName("HistoricalStarCatalogs");
	conf = StelApp::getInstance().getSettings();
	// Catalogues without a coordinate_system used to fall back to the
	// search dialog's current system; keep that value as the initial
	// default so existing configurations behave the same.
	fallbackCoordSystem = conf->value("HistoricalStarCatalogs/fallback_coordinate_system",
	                                  conf->value("search/coordinate_system", "equatorialJ2000")).toString();
	fontSize = StelApp::getInstance().getScreenFontSize();
	connect(&StelApp::getInstance(), &StelApp::screenFontSizeChanged,
	        this, [this](int size){ fontSize = size; });
#ifndef NO_GUI
	dialog = new HistoricalStarCatalogsDialog(this);
	connect(dialog, &StelDialog::visibleChanged,
	        this, &HistoricalStarCatalogs::dialogVisibleChanged);
#endif
}

HistoricalStarCatalogs::~HistoricalStarCatalogs()
{
#ifndef NO_GUI
	delete dialog;
#endif
}

void HistoricalStarCatalogs::init()
{
	texPointer = StelApp::getInstance().getTextureManager().createTexture(
		StelFileMgr::getInstallationDir() + "/textures/pointeur2.png");

	GETSTELMODULE(StelObjectMgr)->registerStelObjectMgr(this);

	addAction("actionShow_HistoricalStarCatalogs_dialog",
	          N_("Historical Star Catalogs"),
	          N_("Historical star catalogues"),
	          "dialogVisible");

#ifndef NO_GUI
	try
	{
		StelGui* gui = dynamic_cast<StelGui*>(StelApp::getInstance().getGui());
		if (gui != Q_NULLPTR)
		{
			toolbarButton = new StelButton(Q_NULLPTR,
			                               QPixmap(":/graphicGui/btConstellationLabels-on.png"),
			                               QPixmap(":/graphicGui/btConstellationLabels-off.png"),
			                               QPixmap(":/graphicGui/miscGlow32x32.png"),
			                               "actionShow_HistoricalStarCatalogs_dialog",
			                               false);
			toolbarButton->setToolTip(q_("Historical star catalogues"));
			gui->getButtonBar()->addButton(toolbarButton, "065-pluginsGroup");
		}
	}
	catch (std::runtime_error& e)
	{
		qWarning() << "Unable to create toolbar button for HistoricalStarCatalogs plugin: " << e.what();
	}
#endif
}

void HistoricalStarCatalogs::deinit()
{
	objects.clear();
	texPointer.clear();
}

bool HistoricalStarCatalogs::configureGui(bool show)
{
#ifdef NO_GUI
	Q_UNUSED(show)
	return false;
#else
	if (show)
		dialog->setVisible(true);
	return true;
#endif
}

bool HistoricalStarCatalogs::isDialogVisible() const
{
#ifdef NO_GUI
	return false;
#else
	return dialog->visible();
#endif
}

void HistoricalStarCatalogs::setDialogVisible(bool visible)
{
#ifdef NO_GUI
	Q_UNUSED(visible)
#else
	dialog->setVisible(visible);
	emit dialogVisibleChanged(visible);
#endif
}

double HistoricalStarCatalogs::getCallOrder(StelModuleActionName actionName) const
{
	if (actionName == StelModule::ActionDraw)
		return StelApp::getInstance().getModuleMgr().getModule("LandscapeMgr")->getCallOrder(actionName) + 10.;
	return 0;
}

void HistoricalStarCatalogs::draw(StelCore* core)
{
	if (objects.isEmpty())
		return;

	StelProjectorP prj = core->getProjection(StelCore::FrameJ2000);
	StelPainter painter(prj);
	QFont font = QGuiApplication::font();
	font.setPixelSize(fontSize);
	painter.setFont(font);

	for (const auto& obj : std::as_const(objects))
	{
		if (obj)
			obj->draw(core, &painter);
	}

	StelObjectMgr* sObjMgr = GETSTELMODULE(StelObjectMgr);
	if (sObjMgr->getFlagSelectedObjectPointer())
		drawPointer(core, painter);
}

void HistoricalStarCatalogs::drawPointer(StelCore* core, StelPainter& painter)
{
	StelObjectMgr* sObjMgr = GETSTELMODULE(StelObjectMgr);
	const QList<StelObjectP> selected = sObjMgr->getSelectedObject(HistoricalCatalogObject::HISTORICALCATALOGOBJECT_TYPE);
	if (selected.isEmpty() || !texPointer)
		return;

	const StelObjectP obj = selected[0];
	Vec3f pos = obj->getJ2000EquatorialPos(core).toVec3f();
	Vec3f screenpos;
	if (!painter.getProjector()->project(pos, screenpos))
		return;

	painter.setColor(obj->getInfoColor());
	texPointer->bind();
	painter.setBlending(true);
	const float angle = static_cast<float>(StelApp::getInstance().getAnimationTime()) * 40;
	const float scale = StelApp::getInstance().getScreenScale();
	const float radius = 13.f * scale;
	painter.drawSprite2dModeNoDeviceScale(screenpos[0], screenpos[1], radius, angle);
}

QList<StelObjectP> HistoricalStarCatalogs::searchAround(const Vec3d& av, double limitFov, const StelCore* core) const
{
	QList<StelObjectP> result;
	Vec3d v(av);
	v.normalize();
	const double cosLimFov = cos(limitFov * M_PI / 180.);

	for (const auto& obj : objects)
	{
		Vec3d equPos = obj->getJ2000EquatorialPos(core);
		equPos.normalize();
		if (equPos.dot(v) >= cosLimFov)
			result.append(qSharedPointerCast<StelObject>(obj));
	}
	return result;
}

StelObjectP HistoricalStarCatalogs::searchByName(const QString& name) const
{
	for (const auto& obj : objects)
	{
		if (obj->isSearchable() && obj->getEnglishName().toUpper() == name.toUpper())
			return qSharedPointerCast<StelObject>(obj);
	}
	return Q_NULLPTR;
}

StelObjectP HistoricalStarCatalogs::searchByNameI18n(const QString& nameI18n) const
{
	// Names are catalogue data and are not translated, so this is the
	// same lookup as searchByName().
	return searchByName(nameI18n);
}

StelObjectP HistoricalStarCatalogs::searchByID(const QString& id) const
{
	for (const auto& obj : objects)
	{
		if (obj->getID() == id)
			return qSharedPointerCast<StelObject>(obj);
	}
	return searchByName(id);
}

QVector<QPair<QString,StelObjectP>> HistoricalStarCatalogs::listAllObjects(bool inEnglish) const
{
	Q_UNUSED(inEnglish) // names are catalogue data, identical in both cases
	QVector<QPair<QString,StelObjectP>> result;
	for (const auto& obj : objects)
	{
		if (obj->isSearchable())
			result.append({obj->getEnglishName(), StelObjectP(obj)});
	}
	return result;
}

void HistoricalStarCatalogs::clearMarkers()
{
	const int count = objects.size();
	objects.clear();
	emit markersChanged(q_("Cleared %1 catalogue markers.").arg(count));
}

void HistoricalStarCatalogs::setFallbackCoordinateSystem(const QString& key)
{
	if (fallbackCoordSystem == key)
		return;
	fallbackCoordSystem = key;
	conf->setValue("HistoricalStarCatalogs/fallback_coordinate_system", key);
}

QString HistoricalStarCatalogs::catalogDirectory() const
{
	// User directory first, then the installation directory
	// (StelFileMgr search paths are ordered that way).
	QString dir = StelFileMgr::findFile("modules/HistoricalStarCatalogs/starcatalog",
	                                    StelFileMgr::Directory);
	if (!dir.isEmpty())
		return dir;

	const QString appPath = QCoreApplication::applicationDirPath();
	const QStringList candidates = {
		// Layout of the original branch: starcatalog next to the executable.
		appPath + "/starcatalog",
		// Development builds of the original branch.
		appPath + "/../../../../starcatalog",
		// Development builds of this plug-in (source tree).
		appPath + "/../plugins/HistoricalStarCatalogs/data/starcatalog",
		appPath + "/../../plugins/HistoricalStarCatalogs/data/starcatalog",
		appPath + "/../../../plugins/HistoricalStarCatalogs/data/starcatalog",
		appPath + "/../../../../plugins/HistoricalStarCatalogs/data/starcatalog",
		QDir::currentPath() + "/plugins/HistoricalStarCatalogs/data/starcatalog",
	};
	for (const QString& candidate : candidates)
	{
		if (QDir(candidate).exists())
			return QDir(candidate).absolutePath();
	}
	return QString();
}

QStringList HistoricalStarCatalogs::catalogFiles() const
{
	QStringList jsonFiles;
	const QString basePath = catalogDirectory();
	if (basePath.isEmpty())
		return jsonFiles;

	// Preferred order comes from _catalog_list.json.  Entries starting
	// with '#' are present in the file but do not exist under that name,
	// so they are skipped by the existence check, as before.
	QFile configFile(basePath + "/_catalog_list.json");
	if (configFile.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		QJsonParseError parseError;
		const QJsonDocument jsonDoc = QJsonDocument::fromJson(configFile.readAll(), &parseError);
		configFile.close();
		if (parseError.error == QJsonParseError::NoError && jsonDoc.isObject())
		{
			const QJsonArray filesArray = jsonDoc.object().value("files").toArray();
			for (const QJsonValue& fileValue : filesArray)
			{
				if (!fileValue.isString())
					continue;
				// Resolve "." and ".." path parts.
				QStringList pathParts;
				for (const QString& part : fileValue.toString().split('/'))
				{
					if (part == "..")
					{
						if (!pathParts.isEmpty())
							pathParts.removeLast();
					}
					else if (!part.isEmpty() && part != ".")
					{
						pathParts.append(part);
					}
				}
				const QString resolvedPath = pathParts.join('/');
				if (resolvedPath.endsWith(".json", Qt::CaseInsensitive)
				    && QFileInfo(basePath + "/" + resolvedPath).exists())
				{
					jsonFiles.append("starcatalog/" + resolvedPath);
				}
			}
		}
		else
		{
			qWarning() << "HistoricalStarCatalogs: failed to parse _catalog_list.json:"
			           << parseError.errorString();
		}
	}

	// Without a usable list file, fall back to the directory contents.
	if (jsonFiles.isEmpty())
	{
		QDir dir(basePath);
		dir.setNameFilters(QStringList() << "*.json");
		const QFileInfoList fileInfoList = dir.entryInfoList(QDir::Files, QDir::Name);
		for (const QFileInfo& fileInfo : fileInfoList)
		{
			if (fileInfo.fileName() == "_catalog_list.json")
				continue;
			jsonFiles.append("starcatalog/" + fileInfo.fileName());
		}
	}
	return jsonFiles;
}

QString HistoricalStarCatalogs::resolveCatalogFile(const QString& displayPath) const
{
	const QString basePath = catalogDirectory();
	if (basePath.isEmpty())
		return QString();
	QString relativePath = displayPath;
	if (relativePath.startsWith("starcatalog/"))
		relativePath = relativePath.mid(QStringLiteral("starcatalog/").size());
	const QString fullPath = basePath + "/" + relativePath;
	return QFileInfo(fullPath).exists() ? fullPath : QString();
}

namespace
{

//! Parse an epoch string: "Bxxxx.x", "Jxxxx.x", "JDjjjjjjjj.jjj" or a
//! pure number as Julian date.  Returns the Julian date.
double loadEpoch(const QString& epoch)
{
	bool ok = false;
	double res = StelUtils::J2000;

	if (epoch.startsWith("JD", Qt::CaseInsensitive))
	{
		res = epoch.mid(2).toDouble(&ok);
	}
	else if (epoch.startsWith("B", Qt::CaseInsensitive))
	{
		const double epochY = epoch.mid(1).toDouble(&ok);
		if (ok)
			res = StelUtils::getJDFromBesselianEpoch(epochY);
	}
	else if (epoch.startsWith("J", Qt::CaseInsensitive))
	{
		const double epochY = epoch.mid(1).toDouble(&ok);
		if (ok)
			res = StelUtils::getJDFromJulianEpoch(epochY);
	}
	else
	{
		res = epoch.toDouble(&ok);
	}
	return res;
}

//! Parse a "#rrggbb" / "rrggbb" colour.
Vec3f hexColorToVec3f(const QString& hexColor, bool* success)
{
	QString colorStr = hexColor;
	if (colorStr.startsWith('#'))
		colorStr = colorStr.mid(1);

	bool ok = false;
	Vec3f result(0.1f, 1.0f, 0.1f); // default green
	if (colorStr.length() == 6)
	{
		const int r = colorStr.mid(0, 2).toInt(&ok, 16);
		const int g = ok ? colorStr.mid(2, 2).toInt(&ok, 16) : 0;
		const int b = ok ? colorStr.mid(4, 2).toInt(&ok, 16) : 0;
		if (ok)
			result = Vec3f(r / 255.0f, g / 255.0f, b / 255.0f);
	}
	if (!ok)
		qWarning() << "HistoricalStarCatalogs: invalid hex colour:" << hexColor;
	*success = ok;
	return result;
}

//! Parse a coordinate string ("12h34m56s", "+12°34'56\"", "123.45°")
//! into radians.
double stringToDouble(QString input, QValidator::State* state)
{
	int sign = 1;
	if (input.startsWith('-'))
	{
		sign = -1;
		input = input.mid(1);
	}
	else if (input.startsWith('+'))
	{
		input = input.mid(1);
	}

	static const QRegularExpression dmsRx("^\\s*(\\d+)\\s*[d°](\\s*(\\d+(\\.\\d*)?)\\s*[m'](\\s*(\\d+(\\.\\d*)?)\\s*[s\"]\\s*)?)?$",
	                                      QRegularExpression::CaseInsensitiveOption);
	static const QRegularExpression hmsRx("^\\s*(\\d+)\\s*h(\\s*(\\d+(\\.\\d*)?)\\s*[m'](\\s*(\\d+(\\.\\d*)?)\\s*[s\"]\\s*)?)?$",
	                                      QRegularExpression::CaseInsensitiveOption);
	static const QRegularExpression decRx(u8"^(\\d+(\\.\\d*)?)(\\s*\u00b0\\s*)?$");
	static const QRegularExpression badRx("[^hdms0-9 °'\"\\.]", QRegularExpression::CaseInsensitiveOption);
	const QRegularExpressionMatch dmsMatch = dmsRx.match(input);
	const QRegularExpressionMatch hmsMatch = hmsRx.match(input);
	const QRegularExpressionMatch decMatch = decRx.match(input);

	QValidator::State dummy;
	if (state == Q_NULLPTR)
		state = &dummy;

	if (dmsMatch.hasMatch())
	{
		const double degree = dmsMatch.captured(1).toDouble();
		const double minute = dmsMatch.captured(3).toDouble();
		const double second = dmsMatch.captured(6).toDouble();
		if (degree > 360.0 || minute > 60.0 || second > 60.0)
		{
			*state = QValidator::Invalid;
			return 0.0;
		}
		*state = QValidator::Acceptable;
		return (sign * (degree + (minute / 60.0) + (second / 3600.0))) * M_PI / 180.0;
	}
	if (hmsMatch.hasMatch())
	{
		const double hour = hmsMatch.captured(1).toDouble();
		const double minute = hmsMatch.captured(3).toDouble();
		const double second = hmsMatch.captured(6).toDouble();
		if (hour >= 24.0 || minute > 60.0 || second > 60.0)
		{
			*state = QValidator::Invalid;
			return 0.0;
		}
		*state = QValidator::Acceptable;
		return sign * (((360.0 * hour / 24.0) + (minute * 15 / 60.0) + (second * 15 / 3600.0)) * M_PI / 180.0);
	}
	if (decMatch.hasMatch())
	{
		const double dec = decMatch.captured(1).toDouble();
		if (dec > 360.0)
		{
			*state = QValidator::Invalid;
			return 0.0;
		}
		*state = QValidator::Acceptable;
		return sign * (dec * M_PI / 180.0);
	}
	if (input.contains(badRx))
	{
		*state = QValidator::Invalid;
		return 0.0;
	}
	*state = QValidator::Intermediate;
	return 0.0;
}

//! Convert longitude/latitude (radians) in the named coordinate system
//! to a J2000 equatorial unit vector.  Unknown or empty system names use
//! @p fallbackSystem.
Vec3d convertToJ2000(double spinLong, double spinLat,
                     const QString& systemName, const QString& fallbackSystem)
{
	static const QMap<QString, QString> knownSystems = {
		{"equatorialJ2000", "equatorialJ2000"},
		{"equatorial", "equatorial"},
		{"equatorial_dms", "equatorial"},
		{"horizontal", "horizontal"},
		{"galactic", "galactic"},
		{"supergalactic", "supergalactic"},
		{"ecliptic", "ecliptic"},
		{"eclipticJ2000", "eclipticJ2000"},
	};
	QString system = knownSystems.value(systemName);
	if (system.isEmpty())
		system = knownSystems.value(fallbackSystem, "equatorialJ2000");

	StelCore* core = StelApp::getInstance().getCore();
	Vec3d pos;
	if (system == "equatorialJ2000")
	{
		StelUtils::spheToRect(spinLong, spinLat, pos);
	}
	else if (system == "equatorial")
	{
		StelUtils::spheToRect(spinLong, spinLat, pos);
		pos = core->equinoxEquToJ2000(pos, StelCore::RefractionOff);
	}
	else if (system == "horizontal")
	{
		double cx = 3. * M_PI - spinLong; // N is zero, E is 90 degrees
		if (StelApp::getInstance().getFlagSouthAzimuthUsage())
			cx -= M_PI;
		StelUtils::spheToRect(cx, spinLat, pos);
		pos = core->altAzToJ2000(pos, StelCore::RefractionOff);
	}
	else if (system == "galactic")
	{
		StelUtils::spheToRect(spinLong, spinLat, pos);
		pos = core->galacticToJ2000(pos);
	}
	else if (system == "supergalactic")
	{
		StelUtils::spheToRect(spinLong, spinLat, pos);
		pos = core->supergalacticToJ2000(pos);
	}
	else if (system == "eclipticJ2000")
	{
		double ra, dec;
		StelUtils::eclToEqu(spinLong, spinLat,
		                    GETSTELMODULE(SolarSystem)->getEarth()->getRotObliquity(2451545.0),
		                    &ra, &dec);
		StelUtils::spheToRect(ra, dec, pos);
	}
	else // ecliptic (of date)
	{
		double ra, dec;
		StelUtils::eclToEqu(spinLong, spinLat,
		                    GETSTELMODULE(SolarSystem)->getEarth()->getRotObliquity(core->getJDE()),
		                    &ra, &dec);
		StelUtils::spheToRect(ra, dec, pos);
		pos = core->equinoxEquToJ2000(pos, StelCore::RefractionOff);
	}
	return pos;
}

//! Default defining stars (HIP numbers) of the twenty-eight lunar
//! mansions, simplified and traditional characters.
QMap<QString, int> defaultMansions()
{
	return {
		{"角", 65474}, {"亢", 69427}, {"氐", 72622}, {"房", 78265}, {"心", 80112}, {"尾", 82514}, {"箕", 88635},
		{"斗", 92041}, {"牛", 100345}, {"女", 102618}, {"虚", 106278}, {"危", 109074}, {"室", 113963}, {"壁", 1067},
		{"奎", 3693}, {"娄", 8903}, {"胃", 12719}, {"昴", 17499}, {"毕", 20889}, {"觜", 26176}, {"参", 25930},
		{"井", 30343}, {"鬼", 41822}, {"柳", 42313}, {"星", 46390}, {"张", 48356}, {"翼", 53740}, {"轸", 59803},
		{"虛", 106278}, {"婁", 8903}, {"畢", 20889}, {"參", 25930}, {"張", 48356}, {"軫", 59803}
	};
}

struct CatalogDefaults
{
	QString catalogId;
	bool show = true;
	bool updateSearchLists = false;
	bool showNames = true;
	QString coordinateSystem;
	QString defaultIcon = "cross";
	int defaultSize = 6;
	Vec3f defaultColor = Vec3f(0.1f, 1.0f, 0.1f);
};

//! Resolve per-entry icon/size/colour against the catalogue defaults.
//! Returns the marker radius in pixels; @p icon receives the style name.
float resolveMarkerStyle(const QJsonObject& starObj, const CatalogDefaults& defaults,
                         QString& icon, Vec3f& color)
{
	icon = defaults.defaultIcon;
	if (starObj.contains("icon"))
	{
		const QString newIcon = starObj.value("icon").toString();
		if (newIcon == "cross" || newIcon == "circle" || newIcon == "dot")
			icon = newIcon;
		else
			qWarning() << "HistoricalStarCatalogs: invalid icon for" << starObj.value("name").toString();
	}

	float size = static_cast<float>(defaults.defaultSize);
	if (starObj.contains("size"))
	{
		const float newSize = static_cast<float>(starObj.value("size").toDouble());
		if (newSize >= 0.f && newSize <= 9.f)
			size = newSize;
		else
			qWarning() << "HistoricalStarCatalogs: invalid size for" << starObj.value("name").toString();
	}

	if (icon == "cross" && size >= 7.5f)
		icon = "dot";
	if (size >= 8.5f)
		icon = "dot";

	float fSize;
	if (icon == "circle")
		fSize = (5 * size * size - 80 * size + 405) / 32;
	else if (icon == "cross")
		fSize = 12.5f - 1.25f * size;
	else
		fSize = 2.f;

	color = defaults.defaultColor;
	if (starObj.contains("color"))
	{
		bool success = false;
		const Vec3f newColor = hexColorToVec3f(starObj.value("color").toString(), &success);
		if (success)
			color = newColor;
	}
	return fSize;
}

//! Extra catalogue fields shown in the info panel.
QStringList extraInfoLines(const QJsonObject& starObj)
{
	QStringList lines;
	if (starObj.contains("mansion") && !starObj.value("mansion").toString().isEmpty())
		lines.append(QStringLiteral("宿: %1").arg(starObj.value("mansion").toString()));
	if (starObj.contains("id_star") && !starObj.value("id_star").toString().isEmpty())
		lines.append(QStringLiteral("证认: %1").arg(starObj.value("id_star").toString()));
	if (starObj.contains("HIP"))
	{
		QStringList hips;
		for (const QJsonValue& hip : starObj.value("HIP").toArray())
			hips.append(QString::number(hip.toInt()));
		if (!hips.isEmpty())
			lines.append(QStringLiteral("HIP: %1").arg(hips.join(", ")));
	}
	if (starObj.contains("Gaia"))
		lines.append(QStringLiteral("Gaia: %1").arg(starObj.value("Gaia").toVariant().toString()));
	if (starObj.contains("note") && !starObj.value("note").toString().isEmpty())
		lines.append(starObj.value("note").toString());
	return lines;
}

} // anonymous namespace

int HistoricalStarCatalogs::loadCatalogFile(const QString& filePath)
{
	QFile jsonFile(filePath);
	if (!jsonFile.open(QIODevice::ReadOnly))
	{
		qWarning() << "HistoricalStarCatalogs: failed to open file:" << filePath;
		emit markersChanged(q_("Failed to open %1").arg(filePath));
		return 0;
	}

	QJsonParseError parseError;
	const QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonFile.readAll(), &parseError);
	jsonFile.close();
	if (parseError.error != QJsonParseError::NoError)
	{
		qWarning() << "HistoricalStarCatalogs: JSON parse error in" << filePath
		           << ":" << parseError.errorString();
		emit markersChanged(q_("JSON parse error in %1: %2").arg(filePath, parseError.errorString()));
		return 0;
	}
	if (!jsonDoc.isArray())
	{
		qWarning() << "HistoricalStarCatalogs: root is not an array in" << filePath;
		emit markersChanged(q_("Catalogue format error in %1: root is not an array").arg(filePath));
		return 0;
	}

	StelCore* core = StelApp::getInstance().getCore();
	StarMgr* starMgr = GETSTELMODULE(StarMgr);
	int added = 0;
	int skipped = 0;
	bool searchListsChanged = false;

	for (const QJsonValue& catalogValue : jsonDoc.array())
	{
		if (!catalogValue.isObject())
		{
			qWarning() << "HistoricalStarCatalogs: skipping invalid catalogue entry in" << filePath;
			continue;
		}
		const QJsonObject catalogObj = catalogValue.toObject();

		// Optionally jump the simulation time to the catalogue epoch, so
		// that positions of date match the recorded coordinates.
		if (catalogObj.value("use_epoch").toBool(false) && catalogObj.contains("epoch"))
		{
			core->setJD(loadEpoch(catalogObj.value("epoch").toString("J2000.0")));
			core->update(0);
		}

		CatalogDefaults defaults;
		defaults.catalogId = catalogObj.value("id").toString();
		defaults.show = catalogObj.value("show").toBool(true);
		defaults.updateSearchLists = catalogObj.value("update_search_lists").toBool(false);
		defaults.showNames = catalogObj.value("show_names").toBool(true);
		defaults.coordinateSystem = catalogObj.value("coordinate_system").toString();
		if (catalogObj.contains("default_icon"))
		{
			const QString newIcon = catalogObj.value("default_icon").toString();
			if (newIcon == "cross" || newIcon == "circle" || newIcon == "dot")
				defaults.defaultIcon = newIcon;
			else
				qWarning() << "HistoricalStarCatalogs: invalid default icon in" << defaults.catalogId;
		}
		if (catalogObj.contains("default_size"))
		{
			const int newSize = catalogObj.value("default_size").toInt();
			if (newSize >= 0 && newSize <= 7)
				defaults.defaultSize = newSize;
			else
				qWarning() << "HistoricalStarCatalogs: invalid default size in" << defaults.catalogId;
		}
		if (catalogObj.contains("default_color"))
		{
			bool success = false;
			const Vec3f color = hexColorToVec3f(catalogObj.value("default_color").toString(), &success);
			if (success)
				defaults.defaultColor = color;
		}

		// Optional export of the converted coordinates (export_data).
		bool exportData = catalogObj.value("export_data").toBool(false);
		QString exportURL;
		if (exportData)
		{
			exportURL = catalogObj.value("export_URL").toString();
			const QFileInfo pathInfo(exportURL);
			if (!exportURL.isEmpty() && pathInfo.isDir())
				exportURL = QDir(exportURL).filePath("export.json");
			else if (!exportURL.isEmpty() && !pathInfo.suffix().isEmpty()
			         && pathInfo.suffix().toLower() != "json")
			{
				qWarning() << "HistoricalStarCatalogs: invalid export URL, using default path";
				exportURL.clear();
			}
			if (exportURL.isEmpty())
				exportURL = QDir(QCoreApplication::applicationDirPath()).filePath("data/export.json");

			QDir exportDir(QFileInfo(exportURL).path());
			if (!exportDir.exists() && !exportDir.mkpath("."))
			{
				qCritical() << "HistoricalStarCatalogs: failed to create export directory:"
				            << exportDir.path();
				exportData = false;
			}
		}
		QJsonArray exportArray;

		if (!catalogObj.contains("data") || !catalogObj.value("data").isArray())
		{
			qWarning() << "HistoricalStarCatalogs: catalogue missing data array:" << defaults.catalogId;
			continue;
		}
		const QJsonArray starArray = catalogObj.value("data").toArray();

		auto addMarker = [&](const QJsonObject& starObj, const Vec3d& pos) {
			const QString name = starObj.value("name").toString();
			if (!defaults.show)
				return;
			if (name.isEmpty())
			{
				// As in the original implementation, unnamed entries
				// are not plotted.
				++skipped;
				return;
			}
			QString icon;
			Vec3f color;
			const float fSize = resolveMarkerStyle(starObj, defaults, icon, color);
			objects.append(HistoricalCatalogObjectP(new HistoricalCatalogObject(
				name, defaults.catalogId, pos, icon, color, fSize,
				defaults.showNames, defaults.updateSearchLists, extraInfoLines(starObj))));
			++added;
			if (defaults.updateSearchLists)
				searchListsChanged = true;
		};

		auto appendExport = [&](const QJsonObject& starObj, double raHours, double decDeg) {
			QJsonObject exportObj;
			exportObj["name"] = starObj.value("name").toString();
			if (starObj.contains("mansion"))
				exportObj["mansion"] = starObj.value("mansion").toString();
			exportObj["x"] = starObj.value("x");
			exportObj["y"] = starObj.value("y");
			if (starObj.contains("io_degree"))
				exportObj["io_degree"] = starObj.value("io_degree").toDouble();
			if (starObj.contains("size"))
				exportObj["size"] = starObj.value("size").toInt();
			exportObj["ra"] = raHours;
			exportObj["dec"] = decDeg;
			if (starObj.contains("id_star"))
				exportObj["id_star"] = starObj.value("id_star").toString();
			if (starObj.contains("HIP"))
			{
				const QJsonArray hipArray = starObj.value("HIP").toArray();
				if (!hipArray.isEmpty())
				{
					const StelObjectP star = starMgr->searchHP(hipArray.at(0).toInt(0));
					if (star)
					{
						double ra, dec;
						StelUtils::rectToSphe(&ra, &dec, star->getEquinoxEquatorialPosAuto(core));
						double idRa = ra * 12 / M_PI;
						if (idRa < 0)
							idRa += 24;
						exportObj["id_ra"] = idRa;
						exportObj["id_dec"] = dec * 180 / M_PI;
					}
				}
			}
			if (starObj.contains("note"))
				exportObj["note"] = starObj.value("note").toString();
			exportArray.append(exportObj);
		};

		if (defaults.coordinateSystem == "equatorial_cn")
		{
			// Traditional Chinese equatorial coordinates: x is the
			// distance into the lunar mansion (入宿度), y the polar
			// distance (去极度), both in a circle of typically 365.25
			// degrees.  The mansion's defining star supplies the
			// right ascension origin at the current simulation epoch.
			double degreesPerCircleX = catalogObj.value("degrees_per_circle").toDouble(365.25);
			double degreesPerCircleY = degreesPerCircleX;
			if (catalogObj.contains("degrees_per_circle_x"))
				degreesPerCircleX = catalogObj.value("degrees_per_circle_x").toDouble();
			if (catalogObj.contains("degrees_per_circle_y"))
				degreesPerCircleY = catalogObj.value("degrees_per_circle_y").toDouble();

			QMap<QString, int> mansions = defaultMansions();
			for (const QJsonValue& mansionValue : catalogObj.value("mansions").toArray())
			{
				const QJsonObject mansionObj = mansionValue.toObject();
				const QString name = mansionObj.value("name").toString();
				if (!name.isEmpty())
					mansions[name] = mansionObj.value("defining_star").toInt();
			}

			for (const QJsonValue& starValue : starArray)
			{
				if (!starValue.isObject())
					continue;
				const QJsonObject starObj = starValue.toObject();
				const QString name = starObj.value("name").toString();
				const QString mansion = starObj.value("mansion").toString();

				double x = starObj.value("x").toDouble(-1);
				double y = -1;
				if (starObj.contains("y"))
					y = starObj.value("y").toDouble();
				else if (starObj.contains("io_degree"))
					y = degreesPerCircleY / 4 - starObj.value("io_degree").toDouble();
				else
				{
					++skipped;
					continue;
				}

				if (mansion.isEmpty() || x == -1 || y == -1)
				{
					qWarning() << "HistoricalStarCatalogs: skipping entry with missing mansion:" << name;
					++skipped;
					continue;
				}
				if (x < 0 || x > degreesPerCircleX)
				{
					qWarning() << "HistoricalStarCatalogs: invalid mansion degree:" << name;
					++skipped;
					continue;
				}
				if (y < 0 || y > degreesPerCircleY / 2)
				{
					qWarning() << "HistoricalStarCatalogs: invalid polar distance:" << name;
					++skipped;
					continue;
				}
				if (!mansions.contains(mansion))
				{
					qWarning() << "HistoricalStarCatalogs: mansion not found:" << mansion;
					++skipped;
					continue;
				}
				const int linkStar = mansions.value(mansion);
				const StelObjectP definingStar = linkStar > 0 ? starMgr->searchHP(linkStar) : StelObjectP();
				if (!definingStar)
				{
					qWarning() << "HistoricalStarCatalogs: defining star not found for mansion"
					           << mansion << ":" << linkStar;
					++skipped;
					continue;
				}

				double ra, dec;
				StelUtils::rectToSphe(&ra, &dec, definingStar->getEquinoxEquatorialPosAuto(core));
				const double lon = ra + x * 2.0 * M_PI / degreesPerCircleX;
				const double lat = (90.0 - (y * 360.0 / degreesPerCircleY)) * M_PI / 180.0;
				const Vec3d pos = convertToJ2000(lon, lat, "equatorial", fallbackCoordSystem);
				addMarker(starObj, pos);

				if (exportData)
				{
					double raHours = lon * 12 / M_PI;
					if (raHours < 0)
						raHours += 24;
					appendExport(starObj, raHours, lat * 180 / M_PI);
				}
			}
		}
		else
		{
			for (const QJsonValue& starValue : starArray)
			{
				if (!starValue.isObject())
					continue;
				const QJsonObject starObj = starValue.toObject();
				const QString name = starObj.value("name").toString();
				const QString xCoord = starObj.value("x").toString();
				const QString yCoord = starObj.value("y").toString();
				if (xCoord.isEmpty() || yCoord.isEmpty())
				{
					qWarning() << "HistoricalStarCatalogs: skipping entry with missing coordinates:" << name;
					++skipped;
					continue;
				}

				QValidator::State state;
				const double x = stringToDouble(xCoord, &state);
				if (state != QValidator::Acceptable)
				{
					qWarning() << "HistoricalStarCatalogs: skipping entry with wrong coordinates:" << name;
					++skipped;
					continue;
				}
				const double y = stringToDouble(yCoord, &state);
				if (state != QValidator::Acceptable)
				{
					qWarning() << "HistoricalStarCatalogs: skipping entry with wrong coordinates:" << name;
					++skipped;
					continue;
				}

				const Vec3d pos = convertToJ2000(x, y, defaults.coordinateSystem, fallbackCoordSystem);
				addMarker(starObj, pos);

				if (exportData)
				{
					double raHours = x * 12 / M_PI;
					if (raHours < 0)
						raHours += 24;
					appendExport(starObj, raHours, y * 180 / M_PI);
				}
			}
		}

		if (exportData)
		{
			QJsonObject rootObj;
			rootObj["metadata"] = QJsonObject{
				{"export_date", QDateTime::currentDateTime().toString(Qt::ISODate)},
				{"star_count", starArray.size()}
			};
			rootObj["data"] = exportArray;

			QFile file(exportURL);
			if (!file.open(QIODevice::WriteOnly))
			{
				qCritical() << "HistoricalStarCatalogs: failed to open export file:" << exportURL;
			}
			else
			{
				file.write(QJsonDocument(rootObj).toJson(QJsonDocument::Indented));
				file.close();
				qInfo() << "HistoricalStarCatalogs: exported" << exportArray.size()
				        << "stars to" << exportURL;
			}
		}
	}

	if (searchListsChanged)
		emit core->updateSearchLists();

	emit markersChanged(q_("Loaded %1: %2 markers added, %3 entries skipped, %4 markers in total.")
	                    .arg(QFileInfo(filePath).fileName()).arg(added).arg(skipped).arg(objects.size()));
	return added;
}
