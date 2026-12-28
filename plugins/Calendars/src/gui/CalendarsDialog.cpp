/*
 * Calendars plug-in for Stellarium
 *
 * Copyright (C) 2020 Georg Zotti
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
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include <QRegularExpression>
#include <QSignalBlocker>

#include "Calendars.hpp"
#include "CalendarsDialog.hpp"
#include <algorithm>
#include "ui_calendarsDialog.h"

#include "StelApp.hpp"
#include "StelVersion.hpp"
#include "StelGui.hpp"
#include "StelModule.hpp"
#include "StelModuleMgr.hpp"
#include "StelTranslator.hpp"
#include "StelUtils.hpp"

// We only need to include calendars when we have to call special functions.
#include "JulianCalendar.hpp"
#include "RevisedJulianCalendar.hpp"
#include "GregorianCalendar.hpp"
#include "ByzantineCalendar.hpp"
#include "ChineseCalendar.hpp"
#include "ChineseEras.hpp"
#include <QCompleter>
//#include "MayaHaabCalendar.hpp"
//#include "MayaTzolkinCalendar.hpp"
//#include "AztecXihuitlCalendar.hpp"
//#include "AztecTonalpohualliCalendar.hpp"


CalendarsDialog::CalendarsDialog()
	: StelDialog("Calendars")
	, cal(nullptr)
{
	ui = new Ui_calendarsDialog();
}

CalendarsDialog::~CalendarsDialog()
{
	delete ui; ui=nullptr;
}

void CalendarsDialog::retranslate()
{
	if (dialog)
	{
		ui->retranslateUi(dialog);
		setAboutHtml();
		if (cal && cal->getCal("Chinese"))
			populateChineseParts(cal->getCal("Chinese")->getDate());
	}
}

void CalendarsDialog::createDialogContent()
{
	cal = GETSTELMODULE(Calendars);
	ui->setupUi(dialog);

	// Kinetic scrolling
	kineticScrollingList << ui->aboutTextBrowser;
	StelGui* gui= static_cast<StelGui*>(StelApp::getInstance().getGui());
	enableKineticScrolling(gui->getFlagUseKineticScrolling());
	connect(gui, &StelGui::flagUseKineticScrollingChanged, this, &CalendarsDialog::enableKineticScrolling);

	connect(&StelApp::getInstance(), &StelApp::languageChanged, this, &CalendarsDialog::retranslate);
	connect(ui->titleBar, &TitleBar::closeClicked, this, &StelDialog::close);
	connect(ui->titleBar, &TitleBar::movedTo, this, &StelDialog::handleMovedTo);

	connect(ui->restoreDefaultsButton, &QPushButton::clicked, this, &CalendarsDialog::resetCalendarsSettings);
	setAboutHtml();

#ifdef STELLARIUM_RELEASE_BUILD
	ui->labelRDvalue->hide();
	ui->labelRD->hide();
#else
	connect(cal->getCal("Julian"), &JulianCalendar::jdChanged, this, [=](double jd){ui->labelRDvalue->setText(QString::number(Calendar::fixedFromJD(jd, true)));});
#endif

	// MAKE SURE to connect each calendar's partsChanged to a respective populate... method here.
	connect(cal->getCal("Julian"),             &Calendar::partsChanged, this, &CalendarsDialog::populateJulianParts);
	connect(cal->getCal("RevisedJulian"),      &Calendar::partsChanged, this, &CalendarsDialog::populateRevisedJulianParts);
	connect(cal->getCal("Gregorian"),          &Calendar::partsChanged, this, &CalendarsDialog::populateGregorianParts);
	connect(cal->getCal("Byzantine"),          &Calendar::partsChanged, this, &CalendarsDialog::populateByzantineParts);
	connect(cal->getCal("ISO"),                &Calendar::partsChanged, this, &CalendarsDialog::populateISOParts);
	connect(cal->getCal("MayaLongCount"),      &Calendar::partsChanged, this, &CalendarsDialog::populateMayaLongCountParts);
	connect(cal->getCal("MayaHaab"),           &Calendar::partsChanged, this, &CalendarsDialog::populateMayaHaabParts);
	connect(cal->getCal("MayaTzolkin"),        &Calendar::partsChanged, this, &CalendarsDialog::populateMayaTzolkinParts);
	connect(cal->getCal("AztecXihuitl"),       &Calendar::partsChanged, this, &CalendarsDialog::populateAztecXihuitlParts);
	connect(cal->getCal("AztecTonalpohualli"), &Calendar::partsChanged, this, &CalendarsDialog::populateAztecTonalpohualliParts);
	connect(cal->getCal("Chinese"),            &Calendar::partsChanged, this, &CalendarsDialog::populateChineseParts);

	connectBoolProperty(ui->julianCheckBox,             "Calendars.flagShowJulian");
	connectBoolProperty(ui->revisedJulianCheckBox,      "Calendars.flagShowRevisedJulian");
	connectBoolProperty(ui->gregorianCheckBox,          "Calendars.flagShowGregorian");
	connectBoolProperty(ui->isoCheckBox,                "Calendars.flagShowISO");
	connectBoolProperty(ui->romanCheckBox,              "Calendars.flagShowRoman");
	connectBoolProperty(ui->olympicCheckBox,            "Calendars.flagShowOlympic");
	connectBoolProperty(ui->byzantineCheckBox,          "Calendars.flagShowByzantine");
	connectBoolProperty(ui->egyptianCheckBox,           "Calendars.flagShowEgyptian");
	connectBoolProperty(ui->armenianCheckBox,           "Calendars.flagShowArmenian");
	connectBoolProperty(ui->zoroastrianCheckBox,        "Calendars.flagShowZoroastrian");
	connectBoolProperty(ui->copticCheckBox,             "Calendars.flagShowCoptic");
	connectBoolProperty(ui->ethiopicCheckBox,           "Calendars.flagShowEthiopic");
	connectBoolProperty(ui->icelandicCheckBox,          "Calendars.flagShowIcelandic");
	connectBoolProperty(ui->chineseCheckBox,            "Calendars.flagShowChinese");
	connectBoolProperty(ui->chineseHistoricalCheckBox,  "Calendars.flagShowChineseHistorical");
	connectBoolProperty(ui->japaneseCheckBox,           "Calendars.flagShowJapanese");
	connectBoolProperty(ui->koreanCheckBox,             "Calendars.flagShowKorean");
	connectBoolProperty(ui->vietnameseCheckBox,         "Calendars.flagShowVietnamese");
	connectBoolProperty(ui->islamicCheckBox,            "Calendars.flagShowIslamic");
	connectBoolProperty(ui->hebrewCheckBox,             "Calendars.flagShowHebrew");
	connectBoolProperty(ui->oldHinduSolarCheckBox,      "Calendars.flagShowOldHinduSolar");
	connectBoolProperty(ui->oldHinduLunarCheckBox,      "Calendars.flagShowOldHinduLunar");
	connectBoolProperty(ui->newHinduSolarCheckBox,      "Calendars.flagShowNewHinduSolar");
	connectBoolProperty(ui->newHinduLunarCheckBox,      "Calendars.flagShowNewHinduLunar");
	connectBoolProperty(ui->astroHinduSolarCheckBox,    "Calendars.flagShowAstroHinduSolar");
	connectBoolProperty(ui->astroHinduLunarCheckBox,    "Calendars.flagShowAstroHinduLunar");
	connectBoolProperty(ui->tibetanCheckBox,            "Calendars.flagShowTibetan");
	connectBoolProperty(ui->mayaLCCheckBox,             "Calendars.flagShowMayaLongCount");
	connectBoolProperty(ui->mayaHaabCheckBox,           "Calendars.flagShowMayaHaab");
	connectBoolProperty(ui->mayaTzolkinCheckBox,        "Calendars.flagShowMayaTzolkin");
	connectBoolProperty(ui->aztecXihuitlCheckBox,       "Calendars.flagShowAztecXihuitl");
	connectBoolProperty(ui->aztecTonalpohualliCheckBox, "Calendars.flagShowAztecTonalpohualli");
	connectBoolProperty(ui->balineseCheckBox,           "Calendars.flagShowBalinese");
	connectBoolProperty(ui->frenchAstronomicalCheckBox, "Calendars.flagShowFrenchAstronomical");
	connectBoolProperty(ui->frenchArithmeticCheckBox,   "Calendars.flagShowFrenchArithmetic");
	connectBoolProperty(ui->persianArithmeticCheckBox,  "Calendars.flagShowPersianArithmetic");
	connectBoolProperty(ui->persianAstronomicalCheckBox,"Calendars.flagShowPersianAstronomical");
	connectBoolProperty(ui->bahaiArithmeticCheckBox,    "Calendars.flagShowBahaiArithmetic");
	connectBoolProperty(ui->bahaiAstronomicalCheckBox,  "Calendars.flagShowBahaiAstronomical");

	connectBoolProperty(ui->overrideTextColorCheckBox,  "Calendars.flagTextColorOverride");
	ui->textcolorToolButton->setup("Calendars.textColor", "Calendars/text_color");

	connect(cal, &Calendars::mayaCorrelationJDChanged, this,  [=](){ui->mayaCorrelationDisplayLabel->setText(QString("0.0.0.0.0 = JD %1").arg(QString::number(cal->getMayaCorrelationJD())));});

	// MAKE SURE to connect all part edit elements respective ...Changed() method here.
	connect(ui->julianYearSpinBox,        qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::julianChanged);
	connect(ui->julianMonthSpinBox,       qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::julianChanged);
	connect(ui->julianDaySpinBox,         qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::julianChanged);
	connect(ui->revisedJulianYearSpinBox, qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::revisedJulianChanged);
	connect(ui->revisedJulianMonthSpinBox,qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::revisedJulianChanged);
	connect(ui->revisedJulianDaySpinBox,  qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::revisedJulianChanged);
	connect(ui->gregorianYearSpinBox,     qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::gregorianChanged);
	connect(ui->gregorianMonthSpinBox,    qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::gregorianChanged);
	connect(ui->gregorianDaySpinBox,      qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::gregorianChanged);
	connect(ui->byzantineYearSpinBox,     qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::byzantineChanged);
	connect(ui->byzantineMonthSpinBox,    qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::byzantineChanged);
	connect(ui->byzantineDaySpinBox,      qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::byzantineChanged);
	connect(ui->isoYearSpinBox,           qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::isoChanged);
	connect(ui->isoWeekSpinBox,           qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::isoChanged);
	connect(ui->isoDaySpinBox,            qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::isoChanged);
	connect(ui->baktunSpinBox,            qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::mayaLongCountChanged);
	connect(ui->katunSpinBox,             qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::mayaLongCountChanged);
	connect(ui->tunSpinBox,               qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::mayaLongCountChanged);
	connect(ui->uinalSpinBox,             qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::mayaLongCountChanged);
	connect(ui->kinSpinBox,               qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::mayaLongCountChanged);
	// TODO: Indirect handling of Haab/Tzolkin and Xihuitl/Tonalpohualli, with going back and forth to dates set in the GUI elements.
	//connect(ui->haabMonthSpinBox, qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::mayaHaabChanged);
	//connect(ui->haabDaySpinBox,   qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::mayaHaabChanged);
	//connect(ui->tzolkinNumberSpinBox, qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::mayaTzolkinChanged);
	//connect(ui->tzolkinNameSpinBox,   qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::mayaTzolkinChanged);
	// In the first version, only switch full Tzolkin/Haab/Xihuitl/Tonalpohualli cycles. Later versions should allow configuring a date combination and trigger previous/next.
	StelCore *core=StelApp::getInstance().getCore();
	connect(ui->previousHaabButton,          &QPushButton::clicked, this, [=](){ core->addSolarDays(-365.);});
	connect(ui->nextHaabButton,              &QPushButton::clicked, this, [=](){ core->addSolarDays(365.);});
	connect(ui->previousTzolkinButton,       &QPushButton::clicked, this, [=](){ core->addSolarDays(-260.);});
	connect(ui->nextTzolkinButton,           &QPushButton::clicked, this, [=](){ core->addSolarDays(260.);});
	connect(ui->previousXihuitlButton,       &QPushButton::clicked, this, [=](){ core->addSolarDays(-365.);});
	connect(ui->nextXihuitlButton,           &QPushButton::clicked, this, [=](){ core->addSolarDays(365.);});
	connect(ui->previousTonalpohualliButton, &QPushButton::clicked, this, [=](){ core->addSolarDays(-260.);});
	connect(ui->nextTonalpohualliButton,     &QPushButton::clicked, this, [=](){ core->addSolarDays(260.);});
	connect(ui->chineseCycleSpinBox, qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::chineseChanged);
	connect(ui->chineseYearSpinBox,  qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::chineseChanged);
	connect(ui->chineseMonthComboBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &CalendarsDialog::chineseChanged);
	connect(ui->chineseDaySpinBox,   qOverload<int>(&QSpinBox::valueChanged), this, &CalendarsDialog::chineseChanged);
	connect(ui->previousChineseMonthButton, &QPushButton::clicked, this, [=](){ stepChineseMonth(-1);});
	connect(ui->nextChineseMonthButton,     &QPushButton::clicked, this, [=](){ stepChineseMonth(1);});
	connect(ui->previousChineseYearButton,  &QPushButton::clicked, this, [=](){ stepChineseYear(-1);});
	connect(ui->nextChineseYearButton,      &QPushButton::clicked, this, [=](){ stepChineseYear(1);});
	connect(ui->previousChineseDayButton,   &QPushButton::clicked, this, [=](){ core->addSolarDays(-1.);});
	connect(ui->nextChineseDayButton,       &QPushButton::clicked, this, [=](){ core->addSolarDays(1.);});
	connectIntProperty(ui->mayaCorrelationSpinBox, "Calendars.mayaCorrelationJD");

	// Fill the era name combo box. Era and polity names are proper nouns and
	// stay in Chinese characters. Typing filters the list.
	QVector<int> eraOrder;
	for (int i=0; i<chineseEras().size(); i++)
		eraOrder.append(i);
	std::sort(eraOrder.begin(), eraOrder.end(), [](int a, int b){
		return chineseEras().at(a).startJdn<chineseEras().at(b).startJdn; });
	for (int i : eraOrder)
	{
		const ChineseEra &era=chineseEras().at(i);
		const int firstYear=(era.firstLunarYear<0) ? era.firstLunarYear-1 : era.firstLunarYear;
		const int lastYear=firstYear+(era.endEraYear-era.startEraYear);
		ui->chineseEraComboBox->addItem(QString("%1 · %2 (%3, %4-%5)")
			.arg(era.polity, era.era, era.ruler)
			.arg(firstYear).arg(lastYear), i);
	}
	ui->chineseEraComboBox->completer()->setMaxVisibleItems(10);
	ui->chineseEraComboBox->completer()->setFilterMode(Qt::MatchContains);
	ui->chineseEraComboBox->completer()->setCaseSensitivity(Qt::CaseInsensitive);
	connect(ui->chineseEraComboBox, qOverload<int>(&QComboBox::currentIndexChanged),
		this, &CalendarsDialog::chineseEraSelectionChanged);
	connect(ui->chineseEraGoButton, &QPushButton::clicked, this, &CalendarsDialog::chineseEraGo);
	connect(ui->chineseEraYearSpinBox, qOverload<int>(&QSpinBox::valueChanged), this,
		[this](int eraYear){ if (ui->chineseEraComboBox->currentIndex()>=0) rebuildChineseEraMonths(ui->chineseEraComboBox->currentData().toInt(), eraYear); });
	// Preselect the era of the current date, if any.
	{
		const QVector<int> parts=cal->getCal("Chinese")->getDate();
		if (parts.size()>=5)
		{
			const QList<const ChineseEra*> eras=chineseErasForJdn(ChineseCalendar::fixedFromChinese(parts)+1721425);
			if (!eras.isEmpty())
				ui->chineseEraComboBox->setCurrentIndex(ui->chineseEraComboBox->findData(int(eras.first()-chineseEras().constData())));
		}
	}
	chineseEraSelectionChanged(ui->chineseEraComboBox->currentIndex());

	// Fill the Chinese tab immediately; afterwards partsChanged keeps it current.
	populateChineseParts(cal->getCal("Chinese")->getDate());
}

void CalendarsDialog::setAboutHtml(void)
{
	// Regexp to replace {text} with an HTML link.
	static const QRegularExpression a_rx("[{]([^{]*)[}]");

	QString html = "<html><head></head><body>";
	html += "<h2>" + q_("Calendars Plug-in") + "</h2><table class='layout' width=\"90%\">";
	html += "<tr width=\"30%\"><td><strong>" + q_("Version") + ":</strong></td><td>" + PACKAGE_VERSION + "</td></tr>";
	html += "<tr><td><strong>" + q_("License") + ":</strong></td><td>" + CALENDARS_PLUGIN_LICENSE + "</td></tr>";
	html += "<tr><td><strong>" + q_("Author") + ":</strong></td><td>Georg Zotti</td></tr>";
	//html += "<tr><td><strong>" + q_("Contributors") + ":</strong></td><td> List with br separators </td></tr>";
	html += "</table>";

	html += "<p>" + q_("The Calendars plugin provides an interface to various calendars used around the world.") + "</p>";
	html += "<ul><li>" + q_("Julian Calendar") + "</li>";
	html += "<li>" + q_("Gregorian Calendar") + "</li>";
	html += "<li>" + q_("Revised Julian Calendar (Milankovi&#x107;)") + "</li>";
	html += "<li>" + q_("ISO Weeks") + "</li>";
	html += "<li>" + q_("Icelandic calendar") + "</li>";
	html += "<li>" + q_("Roman (Julian) calendar") + "</li>";
	html += "<li>" + q_("Byzantine calendar (Annus Mundi)") + "</li>";
	html += "<li>" + q_("Olympiad calendar") + "</li>";
	html += "<li>" + q_("Egyptian calendar") + "</li>";
	html += "<li>" + q_("Armenian calendar") + "</li>";
	html += "<li>" + q_("Zoroastrian calendar") + "</li>";
	html += "<li>" + q_("Coptic calendar") + "</li>";
	html += "<li>" + q_("Ethiopic calendar") + "</li>";

	html += "<li>" + q_("Islamic Calendar (algorithmic)") + "</li>";
	html += "<li>" + q_("Hebrew Calendar") + "</li>";
	html += "<li>" + q_("French Revolution calendar (astronomical version of 1793)") + "</li>";
	html += "<li>" + q_("French Revolution calendar (arithmetic version of 1795)") + "</li>";
	html += "<li>" + q_("Persian calendar (arithmetic version)") + "</li>";
	html += "<li>" + q_("Persian calendar (astronomical version)") + "</li>";
	html += "<li>" + q_("Bahá’í calendar (arithmetic version)") + "</li>";
	html += "<li>" + q_("Bahá’í calendar (astronomical version)") + "</li>";

	html += "<li>" + q_("Old Hindu Solar and Lunar calendars") + "</li>";
	html += "<li>" + q_("New Hindu Solar and Lunar calendars") + "</li>";
	html += "<li>" + q_("Astronomically 'accurate' Hindu Solar and Lunar calendars") + "</li>";
	html += "<li>" + q_("Tibetan (Phuglugs, Phug-pa, K&#x101;lacakra) calendar") + "</li>";
	html += "<li>" + q_("Chinese calendar") + "</li>";
	html += "<p>" + q_("The Chinese calendar follows the rules of 1645 (Qing dynasty). Dates before 1645 are proleptic and may differ from the historical calendar by a day or in the leap month. Era names (nianhao) are shown for the historical date; parallel regimes can give several era names for one date. Era and historical month data adapted from the Dharma Drum Buddhist College Time Authority Database (CC BY-SA 3.0).") + "</p>";
	html += "<li>" + q_("Japanese calendar") + "</li>";
	html += "<li>" + q_("Korean calendar") + "</li>";
	html += "<li>" + q_("Vietnamese calendar") + "</li>";
	html += "<li>" + q_("Balinese Pawukon calendar") + "</li>";
	html += "<li>" + q_("Maya calendars") + "</li>";
	html += "<li>" + q_("Aztec calendars") + "</li>";
	html += "</ul>";
	html += "<p>" + q_("The plugin is still under development. Please cross-check results and report errors.") + "</p>";
	html += "<p>" + q_("For some calendars, we welcome proper formatting suggestions by actual users.") + "</p>";

	html += "<h3>" + q_("Publications") + "</h3>";
	html += "<p>"  + q_("If you use this plugin in your publications, please cite:") + "</p>";
	html += "<p><ul>";
	html += "<li>" + QString("{Georg Zotti, Susanne M. Hoffmann, Alexander Wolf, Fabien Chéreau, Guillaume Chéreau: The simulated sky: Stellarium for cultural astronomy research.} Journal for Skyscape Archaeology, 6.2, 2021, pp. 221-258.")
			.toHtmlEscaped().replace(a_rx, "<a href=\"https://doi.org/10.1558/jsa.17822\">\\1</a>") + "</li>";
	html += "</ul></p>";

	html += "<h3>" + q_("References") + "</h3>";
	html += "<p>"  + q_("This plugin is based on:");
	html += "<ul>";
	html += "<li>" + QString("{Edward M. Reingold, Nachum Dershowitz: Calendrical Calculations.} The Ultimate Edition. Cambridge University Press 2018.")
			.toHtmlEscaped().replace(a_rx, "<a href=\"https://doi.org/10.1017/9781107415058\">\\1</a>") + "</li>";
	html += "</ul></p>";

	html += StelApp::getInstance().getModuleMgr().getStandardSupportLinksInfo("Calendars plugin");
	html += "</body></html>";

	StelGui* gui = dynamic_cast<StelGui*>(StelApp::getInstance().getGui());
	if(gui)
	{
		QString htmlStyleSheet(gui->getStelStyle().htmlStyleSheet);
		ui->aboutTextBrowser->document()->setDefaultStyleSheet(htmlStyleSheet);
	}
	ui->aboutTextBrowser->setHtml(html);
}

void CalendarsDialog::resetCalendarsSettings()
{
	if (askConfirmation())
	{
		qDebug() << "[Calendars] restore defaults...";
		cal->restoreDefaultSettings();
	}
	else
		qDebug() << "[Calendars] restore defaults cancelled.";
}

void CalendarsDialog::populateJulianParts(QVector<int> parts)
{
	ui->julianYearSpinBox->setValue(parts.at(0));
	ui->julianMonthSpinBox->setValue(parts.at(1));
	ui->julianDaySpinBox->setValue(parts.at(2));

	// If the GUI wants to show other related data, we can find the sender. (nullptr when this slot is called directly!)
	JulianCalendar *jul=dynamic_cast<JulianCalendar*>(sender());
	if (jul)
		ui->julianWeekdayLineEdit->setText(jul->weekday(jul->getJD()));
}

void CalendarsDialog::populateRevisedJulianParts(QVector<int> parts)
{
	ui->revisedJulianYearSpinBox->setValue(parts.at(0));
	ui->revisedJulianMonthSpinBox->setValue(parts.at(1));
	ui->revisedJulianDaySpinBox->setValue(parts.at(2));

	// If the GUI wants to show other related data, we can find the sender. (nullptr when this slot is called directly!)
	RevisedJulianCalendar *rjul=dynamic_cast<RevisedJulianCalendar*>(sender());
	if (rjul)
		ui->revisedJulianWeekdayLineEdit->setText(rjul->weekday(rjul->getJD()));
}

void CalendarsDialog::populateGregorianParts(QVector<int> parts)
{
	ui->gregorianYearSpinBox->setValue(parts.at(0));
	ui->gregorianMonthSpinBox->setValue(parts.at(1));
	ui->gregorianDaySpinBox->setValue(parts.at(2));

	GregorianCalendar *greg=dynamic_cast<GregorianCalendar*>(sender());
	if (greg)
		ui->gregorianWeekdayLineEdit->setText(greg->weekday(greg->getJD()));
}

void CalendarsDialog::populateByzantineParts(QVector<int> parts)
{
	ui->byzantineYearSpinBox->setValue(parts.at(0));
	ui->byzantineMonthSpinBox->setValue(parts.at(1));
	ui->byzantineDaySpinBox->setValue(parts.at(2));

	ByzantineCalendar *cal=dynamic_cast<ByzantineCalendar*>(sender());
	if (cal)
		ui->byzantineWeekdayLineEdit->setText(cal->weekday(cal->getJD()));
}

void CalendarsDialog::populateISOParts(QVector<int> parts)
{
	ui->isoYearSpinBox->setValue(parts.at(0));
	ui->isoWeekSpinBox->setValue(parts.at(1));
	ui->isoDaySpinBox->setValue(parts.at(2));
}

void CalendarsDialog::populateMayaLongCountParts(QVector<int> parts)
{
	ui->baktunSpinBox->setValue(parts.at(0));
	ui->katunSpinBox->setValue(parts.at(1));
	ui->tunSpinBox->setValue(parts.at(2));
	ui->uinalSpinBox->setValue(parts.at(3));
	ui->kinSpinBox->setValue(parts.at(4));
}

void CalendarsDialog::populateMayaHaabParts(QVector<int> parts)
{
	ui->haabMonthSpinBox->setValue(parts.at(0));
	ui->haabDaySpinBox->setValue(parts.at(1));
	Calendar *haab=dynamic_cast<Calendar*>(sender());
	if (haab)
		ui->haabLineEdit->setText(haab->getFormattedDateString());
}

void CalendarsDialog::populateMayaTzolkinParts(QVector<int> parts)
{
	ui->tzolkinNumberSpinBox->setValue(parts.at(0));
	ui->tzolkinNameSpinBox->setValue(parts.at(1));
	Calendar *tzolkin=dynamic_cast<Calendar*>(sender());
	if (tzolkin)
		ui->tzolkinLineEdit->setText(tzolkin->getFormattedDateString());
}

void CalendarsDialog::populateAztecXihuitlParts(QVector<int> parts)
{
	ui->xihuitlMonthSpinBox->setValue(parts.at(0));
	ui->xihuitlDaySpinBox->setValue(parts.at(1));
	Calendar *xihuitl=dynamic_cast<Calendar*>(sender());
	if (xihuitl)
		ui->xihuitlLineEdit->setText(xihuitl->getFormattedDateString());
}

void CalendarsDialog::populateAztecTonalpohualliParts(QVector<int> parts)
{
	ui->tonalpohualliNumberSpinBox->setValue(parts.at(0));
	ui->tonalpohualliNameSpinBox->setValue(parts.at(1));
	Calendar *tonalpohualli=dynamic_cast<Calendar*>(sender());
	if (tonalpohualli)
		ui->tonalpohualliLineEdit->setText(tonalpohualli->getFormattedDateString());
}

/*
 * These slots set the calendar from the associated GUI elements
 */

void CalendarsDialog::julianChanged()
{
	cal->getCal("Julian")->setDate({ui->julianYearSpinBox->value(),
					ui->julianMonthSpinBox->value(),
					ui->julianDaySpinBox->value()});
}

void CalendarsDialog::revisedJulianChanged()
{
	cal->getCal("RevisedJulian")->setDate({ui->revisedJulianYearSpinBox->value(),
					       ui->revisedJulianMonthSpinBox->value(),
					       ui->revisedJulianDaySpinBox->value()});
}

void CalendarsDialog::gregorianChanged()
{
	cal->getCal("Gregorian")->setDate({ui->gregorianYearSpinBox->value(),
					   ui->gregorianMonthSpinBox->value(),
					   ui->gregorianDaySpinBox->value()});
}

void CalendarsDialog::byzantineChanged()
{
	cal->getCal("Byzantine")->setDate({ui->byzantineYearSpinBox->value(),
					   ui->byzantineMonthSpinBox->value(),
					   ui->byzantineDaySpinBox->value()});
}

void CalendarsDialog::isoChanged()
{
	// TODO proper handling of ISO weekday combo box.
	cal->getCal("ISO")->setDate({ui->isoYearSpinBox->value(),
				     ui->isoWeekSpinBox->value(),
				     ui->isoDaySpinBox->value()});
}

void CalendarsDialog::mayaLongCountChanged()
{
	cal->getCal("MayaLongCount")->setDate({ui->baktunSpinBox->value(),
					       ui->katunSpinBox->value(),
					       ui->tunSpinBox->value(),
					       ui->uinalSpinBox->value(),
					       ui->kinSpinBox->value()});
}

void CalendarsDialog::mayaHaabChanged()
{
	cal->getCal("MayaHaab")->setDate({ui->haabMonthSpinBox->value(),
					  ui->haabDaySpinBox->value()});
}

void CalendarsDialog::mayaTzolkinChanged()
{
	cal->getCal("MayaTzolkin")->setDate({ui->tzolkinNumberSpinBox->value(),
					     ui->tzolkinNameSpinBox->value()});
}

void CalendarsDialog::aztecXihuitlChanged()
{
	cal->getCal("AztecXihuitl")->setDate({ui->xihuitlMonthSpinBox->value(),
					      ui->xihuitlDaySpinBox->value()});
}

void CalendarsDialog::aztecTonalpohualliChanged()
{
	cal->getCal("AztecTonalpohualli")->setDate({ui->tonalpohualliNumberSpinBox->value(),
						    ui->tonalpohualliNameSpinBox->value()});
}

void CalendarsDialog::populateChineseParts(QVector<int> parts)
{
	// parts={cycle, year, month, leap-month, day}
	if (parts.size()<5)
		return;
	// partsChanged fires every frame while time flows; the conversion
	// checks below are expensive for distant dates, so skip repeats.
	if (parts==chinesePopulatedParts)
		return;
	chinesePopulatedParts=parts;

	// Block signals while filling the widgets: intermediate combinations
	// (e.g. new year with old month) must not jump the program date around.
	const QSignalBlocker blockCycle(ui->chineseCycleSpinBox);
	const QSignalBlocker blockYear(ui->chineseYearSpinBox);
	const QSignalBlocker blockMonth(ui->chineseMonthComboBox);
	const QSignalBlocker blockDay(ui->chineseDaySpinBox);

		ui->chineseCycleSpinBox->setValue(parts.at(0));
	ui->chineseYearSpinBox->setValue(parts.at(1));
	ui->chineseDaySpinBox->setValue(parts.at(4));
	ui->chineseHuangdiYearLineEdit->setText(QString::number((parts.at(0)-1)*60+parts.at(1)));

	// Month selector lists the months this year actually has: a leap
	// month appears as its own entry (e.g. "leap 6") only in years
	// that have one. Item data encodes month*2+leap.
	ui->chineseMonthComboBox->clear();
	for (int month=1; month<=12; month++)
	{
		ui->chineseMonthComboBox->addItem(QString::number(month), month*2);
		const QVector<int> check=ChineseCalendar::chineseFromFixed(
			ChineseCalendar::fixedFromChinese({parts.at(0), parts.at(1), month, 1, 1}));
		if (check.at(2)==month && check.at(3)!=0)
			ui->chineseMonthComboBox->addItem(
				QString(qc_("leap %1", "Chinese calendar leap month")).arg(month), month*2+1);
	}
	ui->chineseMonthComboBox->setCurrentIndex(
		ui->chineseMonthComboBox->findData(parts.at(2)*2+(parts.at(3)!=0 ? 1 : 0)));

	ChineseCalendar *chinese=dynamic_cast<ChineseCalendar*>(cal->getCal("Chinese"));
	if (!chinese)
		return;

	// {Chinese year, cycle, year, year name, month, month name, "leap"|"", day, day name}
	const QStringList strings=chinese->getDateStrings();
	if (strings.size()>=9)
	{
		ui->chineseYearNameLineEdit->setText(strings.at(3));
		ui->chineseMonthNameLineEdit->setText(strings.at(6).isEmpty() ? strings.at(5)
									 : QString("%1 %2").arg(strings.at(6), strings.at(5)));
		ui->chineseDayNameLineEdit->setText(strings.at(8));
	}
	ui->chineseDateLabel->setText(chinese->getFormattedDateString());

	const QPair<QString,QString> terms=chinese->getSolarTermStrings();
	ui->chineseSolarTermsLineEdit->setText(QString("%1: %2 - %3: %4").arg(
		qc_("Major", "Chinese calendar: Major Solar Term"), terms.first,
		qc_("Minor", "Chinese calendar: Minor Solar Term"), terms.second));
	ui->chineseSolarTermsLineEdit->setCursorPosition(0);

	// Era names covering this date, with the historical month and day
	// from the month table. Parallel regimes and mid-year era changes
	// can give several; list them all.
	const int lunarYear=(parts.at(0)-1)*60+parts.at(1)-1-2696;
	const int jdn=ChineseCalendar::fixedFromChinese(parts)+1721425;
	const QString eraString=chineseHistoricalDateString(jdn, lunarYear, parts.at(2), parts.at(4), parts.at(3)!=0);
	// Historical calendar section: terms as issued (pingqi before
	// 1645) and the historical year/month/day sexagenary names from
	// the month table, per covering regime.
	const QPair<QString,QString> histTerms=chinese->getHistoricalSolarTermStrings();
	// Historical terms apply only while the month table runs:
	// tenth month of Qin Shi Huang 27 to Xuantong 3.
	ui->chineseHistoricalTermsLineEdit->setText((jdn>=1641025 && jdn<=2419445)
		? QString("%1: %2 - %3: %4").arg(
			qc_("Major", "Chinese calendar: Major Solar Term"), histTerms.first,
			qc_("Minor", "Chinese calendar: Minor Solar Term"), histTerms.second)
		: QString());
	ui->chineseHistoricalTermsLineEdit->setCursorPosition(0);
	{
		// Historical year/month/day names in the same format as the
		// astronomical section: stem-branch plus element and animal.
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
		const auto name=[&](int stem, int branch){
			return QString("%1%2 (%3, %4)").arg(stems.at(stem), branches.at(branch),
				elements.at(stem), animals.at(branch)); };
		QStringList yearNames, monthNames, dayNames;
		// Names follow the era selected in the era box, so parallel
		// regimes do not mix in one field.
		int selectedSegment=ui->chineseEraComboBox->currentIndex()>=0
			? ui->chineseEraComboBox->currentData().toInt() : -1;
		bool selectedCovers=false;
		for (const ChineseEra *era : chineseErasForJdn(jdn))
			if (int(era-chineseEras().constData())==selectedSegment) selectedCovers=true;
		if (!selectedCovers && !chineseErasForJdn(jdn).isEmpty())
			selectedSegment=int(chineseErasForJdn(jdn).first()-chineseEras().constData());
		for (const ChineseEra *era : chineseErasForJdn(jdn))
		{
			if (selectedSegment>=0 && int(era-chineseEras().constData())!=selectedSegment)
				continue;
			const int segment=int(era-chineseEras().constData());
			const ChineseMonth *month=chineseMonthForJdn(segment, jdn);
			// Regnal-year segments (Zhou/Qin) have no month table:
			// names follow the astronomical reverse computation.
			const int segLunarYear=month ? era->firstLunarYear+(month->eraYear-era->startEraYear) : lunarYear;
			const int yearIndex=StelUtils::amod(segLunarYear-4, 60);
			int monthNumber=month ? month->month : parts.at(2);
			if (monthNumber==-1) monthNumber=12; // la month
			if (monthNumber==-2) monthNumber=1;
			const int monthStem=StelUtils::amod((yearIndex%10%5)*2+2+(monthNumber-1), 10);
			const int monthBranch=StelUtils::amod(monthNumber+1, 12);
			const int dayIndex=StelUtils::amod(jdn+49, 60);
			yearNames << name(yearIndex%10, yearIndex%12);
			monthNames << name(monthStem, monthBranch);
			dayNames << name(dayIndex%10, dayIndex%12);
		}
		// Day name never differs between regimes; year and month can
		// when calendars disagree on year start or leap placement.
		// Identical values are listed once.
		yearNames.removeDuplicates();
		monthNames.removeDuplicates();
		dayNames.removeDuplicates();
		ui->chineseHistoricalYearNameLineEdit->setText(yearNames.join(QString::fromUtf8("；")));
		ui->chineseHistoricalMonthNameLineEdit->setText(monthNames.join(QString::fromUtf8("；")));
		ui->chineseHistoricalDayNameLineEdit->setText(dayNames.join(QString::fromUtf8("；")));
	}

	ui->chineseProlepticNoteLabel->setText(jdn<1641025
		? qc_("Before the tenth month of the 27th year of Qin Shi Huang (221 BCE), Zhou and Qin regnal years are shown with months and days from the astronomical proleptic calendar. Only the year is certain: month and day may not match the calendar then in use, solar terms may differ by up to two days, and leap-month placement may differ by a month.", "Chinese calendar note")
		: qc_("From the tenth month of the 27th year of Qin Shi Huang (221 BCE) the historical section gives the calendar as issued, from the era and month tables, with mean solar terms (pingqi) before 1645 and true solar terms (dingqi) from 1645. The astronomical section is reverse computation with true sun and moon and may differ from the historical calendar by a day or in the leap month before 1645.", "Chinese calendar note"));
	ui->chineseEraLabel->setText(eraString.isEmpty()
		? (jdn<chineseEraTableFirstJdn() ? qc_("Before era table", "Chinese calendar") : qc_("No era name", "Chinese calendar"))
		: eraString);

	// Keep the era selector in sync with the displayed date: jumping
	// back to today (no era) clears the previous selection. This runs
	// on every frame while time flows, so sync only when the displayed
	// day actually changes; otherwise the user's era selection and
	// era year/month/day edits would be overwritten immediately.
	if (jdn==chineseEraSyncedJdn)
		return;
	chineseEraSyncedJdn=jdn;
	const QSignalBlocker blockEra(ui->chineseEraComboBox);
	const QSignalBlocker blockEraYear(ui->chineseEraYearSpinBox);
	const QList<const ChineseEra*> eras=chineseErasForJdn(jdn);
	if (eras.isEmpty())
	{
		ui->chineseEraComboBox->setCurrentIndex(-1);
		ui->chineseEraComboBox->setEditText(QString());
		ui->chineseEraMonthComboBox->clear();
	}
	else
	{
		const ChineseEra *era=eras.first();
		const int segment=int(era-chineseEras().constData());
		ui->chineseEraComboBox->setCurrentIndex(ui->chineseEraComboBox->findData(segment));
		ui->chineseEraYearSpinBox->setRange(era->startEraYear, era->endEraYear);
		const int eraYear=qBound(era->startEraYear, chineseEraYear(*era, lunarYear), era->endEraYear);
		ui->chineseEraYearSpinBox->setValue(eraYear);
		rebuildChineseEraMonths(segment, eraYear, jdn);
	}
}

void CalendarsDialog::chineseChanged()
{
	const int monthData=ui->chineseMonthComboBox->currentData().toInt();
	if (monthData<2)
		return;
	cal->getCal("Chinese")->setDate({ui->chineseCycleSpinBox->value(),
					 ui->chineseYearSpinBox->value(),
					 monthData/2,
					 monthData%2,
					 ui->chineseDaySpinBox->value()});
}

void CalendarsDialog::stepChineseMonth(int step)
{
	const QVector<int> parts=cal->getCal("Chinese")->getDate();
	if (parts.size()<5)
		return;

	const int rd=ChineseCalendar::fixedFromChinese(parts);
	const int monthStart=rd-parts.at(4)+1;
	const int targetStart=(step>0) ? ChineseCalendar::newMoonOnOrAfter(monthStart+1)
				       : ChineseCalendar::newMoonBefore(monthStart);
	const int targetMonthLength=ChineseCalendar::newMoonOnOrAfter(targetStart+1)-targetStart;
	const int targetDay=qMin(qMax(parts.at(4), 1), targetMonthLength);

	// Shift by whole days so the time of day is preserved.
	StelApp::getInstance().getCore()->addSolarDays(double(targetStart+targetDay-1-rd));
}

void CalendarsDialog::stepChineseYear(int step)
{
	QVector<int> parts=cal->getCal("Chinese")->getDate();
	if (parts.size()<5)
		return;

	int year=parts.at(1)+step;
	if (year>60)
	{
		year-=60;
		parts[0]++;
	}
	else if (year<1)
	{
		year+=60;
		parts[0]--;
	}
	parts[1]=year;

	// A leap month of this number may not exist in the target year.
	if (parts.at(3)!=0)
	{
		const QVector<int> check=ChineseCalendar::chineseFromFixed(ChineseCalendar::fixedFromChinese(parts));
		if (check.at(2)!=parts.at(2) || check.at(3)!=parts.at(3))
			parts[3]=0;
	}
	// The same month may be shorter in the target year.
	const int monthStart=ChineseCalendar::fixedFromChinese({parts.at(0), parts.at(1), parts.at(2), parts.at(3), 1});
	const int monthLength=ChineseCalendar::newMoonOnOrAfter(monthStart+1)-monthStart;
	parts[4]=qMin(qMax(parts.at(4), 1), monthLength);

	cal->getCal("Chinese")->setDate(parts);
}

void CalendarsDialog::chineseEraSelectionChanged(int index)
{
	if (index<0)
		return;
	const int segment=ui->chineseEraComboBox->itemData(index).toInt();
	if (segment<0 || segment>=chineseEras().size())
		return;
	const ChineseEra &era=chineseEras().at(segment);
	const QSignalBlocker blockEraYear(ui->chineseEraYearSpinBox);
	ui->chineseEraYearSpinBox->setRange(era.startEraYear, era.endEraYear);
	ui->chineseEraYearSpinBox->setValue(qBound(era.startEraYear, 1, era.endEraYear));
	rebuildChineseEraMonths(segment, ui->chineseEraYearSpinBox->value());
}

void CalendarsDialog::rebuildChineseEraMonths(int segment, int eraYear, int selectJdn)
{
	// Historical months of this era year in this regime's calendar.
	// They can differ from the proleptic panel months (e.g. Wang Mang's
	// Jianchou year beginning, era changes inside a month), so the era
	// row carries its own month and day fields. Item data is the index
	// into chineseMonths().
	const int previousData=(ui->chineseEraMonthComboBox->currentIndex()>=0) ? ui->chineseEraMonthComboBox->currentData().toInt() : -1;
	const QSignalBlocker blockMonth(ui->chineseEraMonthComboBox);
	ui->chineseEraMonthComboBox->clear();
	int selectIndex=-1;
	for (int i=0; i<chineseMonths().size(); i++)
	{
		const ChineseMonth &month=chineseMonths().at(i);
		if (month.segment!=segment || month.eraYear!=eraYear)
			continue;
		ui->chineseEraMonthComboBox->addItem(month.monthName+QString::fromUtf8("月"), i);
		if (selectJdn>=month.firstJdn && selectJdn<month.firstJdn+month.days)
			selectIndex=ui->chineseEraMonthComboBox->count()-1;
	}
	if (ui->chineseEraMonthComboBox->count()==0 && segment>=0 && segment<chineseEras().size())
	{
		// Regnal-year segment without a month table: list the
		// astronomical months of that year. Item data is the negative
		// of month*2+leap, distinguishing it from month-table indices.
		const ChineseEra &era=chineseEras().at(segment);
		const int segLunarYear=era.firstLunarYear+(eraYear-era.startEraYear);
		const int ordinal=segLunarYear+2697;
		const int cycle=(ordinal-1)/60+1;
		const int yearInCycle=ordinal-(cycle-1)*60;
		static const QStringList monthNames={QString::fromUtf8("正"), QString::fromUtf8("二"),
			QString::fromUtf8("三"), QString::fromUtf8("四"), QString::fromUtf8("五"),
			QString::fromUtf8("六"), QString::fromUtf8("七"), QString::fromUtf8("八"),
			QString::fromUtf8("九"), QString::fromUtf8("十"), QString::fromUtf8("十一"),
			QString::fromUtf8("十二")};
		for (int month=1; month<=12; month++)
		{
			ui->chineseEraMonthComboBox->addItem(monthNames.at(month-1)+QString::fromUtf8("月"), -(month*2));
			const QVector<int> check=ChineseCalendar::chineseFromFixed(
				ChineseCalendar::fixedFromChinese({cycle, yearInCycle, month, 1, 1}));
			if (check.at(2)==month && check.at(3)!=0)
				ui->chineseEraMonthComboBox->addItem(QString::fromUtf8("闰")+monthNames.at(month-1)+QString::fromUtf8("月"), -(month*2+1));
		}
		if (selectJdn>0)
		{
			const QVector<int> astro=ChineseCalendar::chineseFromFixed(selectJdn-1721425);
			selectIndex=ui->chineseEraMonthComboBox->findData(-(astro.at(2)*2+(astro.at(3)!=0 ? 1 : 0)));
			ui->chineseEraDaySpinBox->setValue(astro.at(4));
		}
	}
	if (selectIndex<0 && previousData>=0 && previousData<chineseMonths().size())
	{
		// Keep the same month number and leap state where possible.
		const ChineseMonth &previous=chineseMonths().at(previousData);
		for (int i=0; i<ui->chineseEraMonthComboBox->count(); i++)
		{
			const int data=ui->chineseEraMonthComboBox->itemData(i).toInt();
			if (data<0 || data>=chineseMonths().size())
				continue;
			const ChineseMonth &month=chineseMonths().at(data);
			if (month.month==previous.month && month.leapType==previous.leapType)
				selectIndex=i;
		}
	}
	ui->chineseEraMonthComboBox->setCurrentIndex(qMax(selectIndex, 0));
	if (selectJdn>0 && selectIndex>=0 && ui->chineseEraMonthComboBox->currentData().toInt()>=0)
	{
		const ChineseMonth &month=chineseMonths().at(ui->chineseEraMonthComboBox->currentData().toInt());
		ui->chineseEraDaySpinBox->setValue(month.startDay+selectJdn-month.firstJdn);
	}
}

void CalendarsDialog::chineseEraGo()
{
	if (ui->chineseEraComboBox->currentIndex()<0)
		return;
	const int index=ui->chineseEraComboBox->currentData().toInt();
	if (index<0 || index>=chineseEras().size())
		return;
	const ChineseEra &era=chineseEras().at(index);
	// Prefer the historical calendar: month and day from the panel are
	// read as the recorded date in this era segment's calendar.
	const int eraMonthIndex=ui->chineseEraMonthComboBox->currentData().toInt();
	if (eraMonthIndex<0)
	{
		// Regnal-year segment: jump by astronomical reverse computation.
		const int segLunarYear=era.firstLunarYear+(ui->chineseEraYearSpinBox->value()-era.startEraYear);
		const int ordinal=segLunarYear+2697;
		const int cycle=(ordinal-1)/60+1;
		const int monthData=-eraMonthIndex;
		const int targetRd=ChineseCalendar::fixedFromChinese(
			{cycle, ordinal-(cycle-1)*60, monthData/2, monthData%2, qBound(1, ui->chineseEraDaySpinBox->value(), 30)});
		const int currentRd=ChineseCalendar::fixedFromChinese(cal->getCal("Chinese")->getDate());
		StelApp::getInstance().getCore()->addSolarDays(double(targetRd-currentRd));
		return;
	}
	const ChineseMonth *month=(eraMonthIndex>=0 && eraMonthIndex<chineseMonths().size()
			&& chineseMonths().at(eraMonthIndex).segment==index)
		? &chineseMonths().at(eraMonthIndex) : nullptr;
	if (month)
	{
		const int day=qBound(month->startDay, ui->chineseEraDaySpinBox->value(), month->startDay+month->days-1);
		const int targetJdn=month->firstJdn+day-month->startDay;
		const QVector<int> parts=cal->getCal("Chinese")->getDate();
		const int currentJdn=ChineseCalendar::fixedFromChinese(parts)+1721425;
		StelApp::getInstance().getCore()->addSolarDays(double(targetJdn-currentJdn));
		return;
	}
	const int lunarYear=era.firstLunarYear+(ui->chineseEraYearSpinBox->value()-era.startEraYear);
	// Huangdi epoch: cycle 1, year 1 began in astronomical year -2696 (2697 B.C.).
	const int yearCount=lunarYear+2696;
	const int cycle=int(std::floor(yearCount/60.))+1;
	const int year=yearCount-(cycle-1)*60+1;
	// No historical month record: fall back to the proleptic panel
	// month and the era day field.
	const int monthData=ui->chineseMonthComboBox->currentData().toInt();
	cal->getCal("Chinese")->setDate({cycle, year,
					 monthData/2,
					 monthData%2,
					 ui->chineseEraDaySpinBox->value()});
}
