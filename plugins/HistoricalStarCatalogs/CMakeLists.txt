# CMake config for the HistoricalStarCatalogs plugin
SET(HISTORICALSTARCATALOGS_VERSION "0.2.1")
ADD_DEFINITIONS(-DBUILD_DYNAMIC_PLUGIN=0)
ADD_DEFINITIONS(-DHISTORICALSTARCATALOGS_PLUGIN_VERSION="${HISTORICALSTARCATALOGS_VERSION}")
ADD_DEFINITIONS(-DHISTORICALSTARCATALOGS_PLUGIN_LICENSE="GNU GPLv2 or later")

ADD_SUBDIRECTORY(src)

# Bundled historical star catalogues. They are installed below the usual
# Stellarium data directory as modules/HistoricalStarCatalogs/starcatalog,
# so StelFileMgr::findFile() locates them in both the user directory
# (which takes precedence and may hold user-supplied catalogues) and the
# installation directory.
INSTALL(DIRECTORY data/starcatalog
        DESTINATION ${SDATALOC}/modules/HistoricalStarCatalogs)
