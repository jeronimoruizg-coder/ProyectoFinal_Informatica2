cmake_minimum_required(VERSION 3.16)

project(ProyectoFinalJuego VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Multimedia)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Multimedia)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        DexterNivel1.qrc
        objetos.qrc
        enemigos.qrc
        guacamaya.qrc
        escenarios.qrc
        menu.qrc
        audios.qrc
        nivel2.qrc
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
qt_add_executable(ProyectoFinalJuego
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        juego.h juego.cpp

        dexter.h dexter.cpp
        enemigos.h enemigos.cpp
        objetos.h objetos.cpp
        bomba.h bomba.cpp
        semillaexplosiva.h semillaexplosiva.cpp
        inteligencia.h inteligencia.cpp
        mapa.h mapa.cpp
        nivel1.h nivel1.cpp
        vistanivel1.h vistanivel1.cpp
        recolectables.h recolectables.cpp
        beneficios.h beneficios.cpp
        hormiga.h hormiga.cpp
        jabali.h jabali.cpp
        guacamaya.h guacamaya.cpp
        excremento.h excremento.cpp
        nivel2.h nivel2.cpp
        vistanivel2.h vistanivel2.cpp
        niebla.h niebla.cpp
        armadillo.h armadillo.cpp
        mono.h mono.cpp
        disparoveneno.h disparoveneno.cpp
        nivel2.qrc
        BombaNivel2.qrc
        EscenariosNivel2.qrc
        MapaNivel2.qrc
        ArmadilloNivel2.qrc
        NieblaNivel2.qrc
        MonoNivel2.qrc
        PoderesNivel2.qrc

    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET ProyectoFinalJuego APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(ProyectoFinalJuego SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(ProyectoFinalJuego
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(ProyectoFinalJuego PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Multimedia
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.ProyectoFinalJuego)
endif()
set_target_properties(ProyectoFinalJuego PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS ProyectoFinalJuego
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(ProyectoFinalJuego)
endif()
