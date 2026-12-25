# This is the cmake config file for the Calendars plugin
ADD_DEFINITIONS(-DCALENDARS_PLUGIN_LICENSE="GNU GPLv2 or later")
# This plugin uses PACKAGE_VERSION from StelVersion.hpp, so no define for plugin version.

ADD_SUBDIRECTORY( src )

# Chinese era name data (CC BY-SA 3.0, see the header of the data file).
# Installed as a separate data file below the Stellarium data directory,
# where StelFileMgr::findFile() locates it.
INSTALL(FILES data/chinese_eras.tsv data/chinese_months.tsv
        DESTINATION ${SDATALOC}/modules/Calendars)

IF(ENABLE_SCRIPT_QML)
     FIND_PACKAGE(Qt${QT_VERSION_MAJOR}Qml REQUIRED)
ENDIF(ENABLE_SCRIPT_QML)
