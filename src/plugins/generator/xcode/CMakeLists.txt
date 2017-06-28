set(SOURCES
    xcodebuildsettingmapping.cpp
    xcodebuildsettingmapping.h
    xcodeframeworksbuildphase.cpp
    xcodeframeworksbuildphase.h
    xcodegenerator.cpp
    xcodegenerator.h
    xcodegeneratorplugin.cpp
    xcodegeneratorutils.cpp
    xcodegeneratorutils.h
    xcodeschemesvisitor.cpp
    xcodeschemesvisitor.h
    xcodesourcesbuildphase.cpp
    xcodesourcesbuildphase.h
    )

add_qbs_plugin(xcodegenerator
    DEPENDS qbscore qbsxcode
    SOURCES ${SOURCES}
    )
