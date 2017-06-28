set(PBX_SOURCES
    pbx.h
    pbxbuildfile.cpp
    pbxbuildfile.h
    pbxbuildphase.cpp
    pbxbuildphase.h
    pbxbuildrule.cpp
    pbxbuildrule.h
    pbxcontainer.cpp
    pbxcontainer.h
    pbxcontaineritemproxy.cpp
    pbxcontaineritemproxy.h
    pbxfileencoding.h
    pbxfilereference.cpp
    pbxfilereference.h
    pbxfiletype.cpp
    pbxfiletype.h
    pbxframeworksbuildphase.cpp
    pbxframeworksbuildphase.h
    pbxgroup.cpp
    pbxgroup.h
    pbxlegacytarget.cpp
    pbxlegacytarget.h
    pbxnativetarget.cpp
    pbxnativetarget.h
    pbxobject.cpp
    pbxobject.h
    pbxproducttype.cpp
    pbxproducttype.h
    pbxproject.cpp
    pbxproject.h
    pbxreference.cpp
    pbxreference.h
    pbxshellscriptbuildphase.cpp
    pbxshellscriptbuildphase.h
    pbxsourcesbuildphase.cpp
    pbxsourcesbuildphase.h
    pbxsourcetree.cpp
    pbxsourcetree.h
    pbxtarget.cpp
    pbxtarget.h
    pbxtargetdependency.cpp
    pbxtargetdependency.h
    xcbuildconfiguration.cpp
    xcbuildconfiguration.h
    xcconfigurationlist.cpp
    xcconfigurationlist.h
    xcconfigurationlist_p.h
    )
list_transform_prepend(PBX_SOURCES pbx/)

set(IO_SOURCES
    opensteppropertylist.cpp
    opensteppropertylist.h
    pbxprojectwriter.cpp
    pbxprojectwriter.h
    xcconfigwriter.cpp
    xcconfigwriter.h
    xcschemewriter.cpp
    xcschemewriter.h
    xcsettingswriter.cpp
    xcsettingswriter.h
    )
list_transform_prepend(IO_SOURCES io/)

set(XCCONFIG_SOURCES
    xcconfig.cpp
    xcconfig.h
    )
list_transform_prepend(XCCONFIG_SOURCES xcconfig/)

set(XCSCHEME_SOURCES
    xcscheme.cpp
    xcscheme.h
    )
list_transform_prepend(XCSCHEME_SOURCES xcscheme/)

set(XCSETTINGS_SOURCES
    xcsettings.cpp
    xcsettings.h
    )
list_transform_prepend(XCSETTINGS_SOURCES xcsettings/)

add_qbs_library(qbsxcode
    STATIC
    DEPENDS qbscore
    INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/../corelib"
    SOURCES
        ${PBX_SOURCES}
        ${IO_SOURCES}
        ${XCCONFIG_SOURCES}
        ${XCSCHEME_SOURCES}
        ${XCSETTINGS_SOURCES}
    )
