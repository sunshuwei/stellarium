INCLUDE_DIRECTORIES(
     .
     gui
     ${CMAKE_BINARY_DIR}/plugins/HistoricalStarCatalogs/src
)

LINK_DIRECTORIES(${CMAKE_BINARY_DIR}/src)

SET(HistoricalStarCatalogs_SRCS
     HistoricalStarCatalogs.hpp
     HistoricalStarCatalogs.cpp
     HistoricalCatalogObject.hpp
     HistoricalCatalogObject.cpp
)

IF (STELLARIUM_GUI_MODE STREQUAL "Standard")
LIST(APPEND HistoricalStarCatalogs_SRCS
     gui/HistoricalStarCatalogsDialog.hpp
     gui/HistoricalStarCatalogsDialog.cpp
)
ENDIF (STELLARIUM_GUI_MODE STREQUAL "Standard")

SET(HistoricalStarCatalogs_RES ../resources/HistoricalStarCatalogs.qrc)
IF (${QT_VERSION_MAJOR} EQUAL "5")
     QT5_ADD_RESOURCES(HistoricalStarCatalogs_RES_CXX ${HistoricalStarCatalogs_RES})
ELSE()
     QT_ADD_RESOURCES(HistoricalStarCatalogs_RES_CXX ${HistoricalStarCatalogs_RES})
ENDIF()

SET(HistoricalStarCatalogs_Qt_Libraries
     Qt${QT_VERSION_MAJOR}::Core
     Qt${QT_VERSION_MAJOR}::Gui
     Qt${QT_VERSION_MAJOR}::Widgets
     Qt${QT_VERSION_MAJOR}::OpenGL
     Qt${QT_VERSION_MAJOR}::Svg
)

ADD_LIBRARY(HistoricalStarCatalogs-static STATIC ${HistoricalStarCatalogs_SRCS} ${HistoricalStarCatalogs_RES_CXX})
SET_TARGET_PROPERTIES(HistoricalStarCatalogs-static PROPERTIES OUTPUT_NAME "HistoricalStarCatalogs")
TARGET_LINK_LIBRARIES(HistoricalStarCatalogs-static ${StelMain} ${HistoricalStarCatalogs_Qt_Libraries})
SET_TARGET_PROPERTIES(HistoricalStarCatalogs-static PROPERTIES COMPILE_FLAGS "-DQT_STATICPLUGIN")
ADD_DEPENDENCIES(AllStaticPlugins HistoricalStarCatalogs-static)
SET_TARGET_PROPERTIES(HistoricalStarCatalogs-static PROPERTIES FOLDER "plugins/HistoricalStarCatalogs")
