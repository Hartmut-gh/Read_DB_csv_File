cmake_minimum_required(VERSION 3.16)

project(Read_DB_csv_File VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ohne Qt5:   ohne: Charts  Qml
find_package(QT NAMES Qt6 REQUIRED COMPONENTS Widgets Quick QuickWidgets Graphs)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Quick QuickWidgets Graphs)
# find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Charts)
# find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Charts)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(Read_DB_csv_File
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        categories.h categories.cpp
        managecategories.h managecategories.cpp managecategories.ui
        detailsdialog.h detailsdialog.cpp
        Read_DB_csv_File.qrc
#        chartdialog.h chartdialog.cpp
        chartdialogqtgraphs.h chartdialogqtgraphs.cpp
    )

    qt_policy(SET QTP0001 NEW)

    qt_add_qml_module(Read_DB_csv_File
        URI ChartsDialog
        VERSION 1.0
        QML_FILES
#            main.qml
            Chart.qml
#        IMPORTS
#            QtGraphs
    )

# Define target properties for Android with Qt 6 as:
#    set_property(TARGET Read_DB_csv_File APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(Read_DB_csv_File SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(Read_DB_csv_File
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(Read_DB_csv_File PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Quick
    Qt${QT_VERSION_MAJOR}::QuickWidgets
    Qt${QT_VERSION_MAJOR}::Graphs
)
# Qt${QT_VERSION_MAJOR}::Charts
# Qt${QT_VERSION_MAJOR}::Qml
# Qt${QT_VERSION_MAJOR}::Quick
# Qt${QT_VERSION_MAJOR}::Graphs

# ====================================================================================================
# qInfo Ausgaben unterdrücken:
# ====================================================================================================
target_compile_definitions(Read_DB_csv_File PRIVATE
    $<$<CONFIG:Release>:QT_NO_INFO_OUTPUT>
)
# ====================================================================================================

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.Read_DB_csv_File)
endif()
set_target_properties(Read_DB_csv_File PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS Read_DB_csv_File
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Für FLATPAK-Installation:
install(
    FILES de.hartmutgh.Read_DB_csv_File.metainfo.xml
    DESTINATION share/metainfo
)

# message(STATUS "TRANSLATION_DIR: ${TRANSLATION_DIR}")
# install(FILES ${QM_FILES}
#     DESTINATION ${CMAKE_INSTALL_DATADIR}/Read_DB_csv_File/translations
# )

install(
    FILES resources/icons/Read_DB_csv_File.svg
    DESTINATION share/icons/hicolor/scalable/apps
    RENAME de.hartmutgh.Read_DB_csv_File.svg
)
install(
    FILES resources/icons/64x64/Read_DB_csv_File.png
    DESTINATION share/icons/hicolor/64x64/apps
    RENAME de.hartmutgh.Read_DB_csv_File.png
)
install(
    FILES resources/icons/128x128/Read_DB_csv_File.png
    DESTINATION share/icons/hicolor/128x128/apps
    RENAME de.hartmutgh.Read_DB_csv_File.png
)
install(
    FILES resources/icons/256x256/Read_DB_csv_File.png
    DESTINATION share/icons/hicolor/256x256/apps
    RENAME de.hartmutgh.Read_DB_csv_File.png
)
install(
    FILES resources/icons/512x512/Read_DB_csv_File.png
    DESTINATION share/icons/hicolor/512x512/apps
    RENAME de.hartmutgh.Read_DB_csv_File.png
)

install(
    FILES de.hartmutgh.Read_DB_csv_File.desktop
    DESTINATION share/applications
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Read_DB_csv_File)
endif()


set(COPY_FLATPAK_COMMAND)
if(EXISTS "${CMAKE_SOURCE_DIR}/scripts/copy-flatpak.sh")
    set(COPY_FLATPAK_COMMAND
        COMMAND "${CMAKE_SOURCE_DIR}/scripts/copy-flatpak.sh"
    )
endif()

add_custom_target(flatpak
    COMMAND flatpak-builder --repo=flatpak-repo --force-clean build-flatpak de.hartmutgh.Read_DB_csv_File.yml
    COMMAND flatpak build-bundle flatpak-repo Read_DB_csv_File.flatpak de.hartmutgh.Read_DB_csv_File
    ${COPY_FLATPAK_COMMAND}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)


add_custom_target(flatpak-install
    COMMAND flatpak install --user -y  Read_DB_csv_File.flatpak
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
