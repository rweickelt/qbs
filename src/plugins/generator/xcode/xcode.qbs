import qbs
import "../../qbsplugin.qbs" as QbsPlugin

QbsPlugin {
    Depends { name: "qbsxcode" }

    name: "xcodegenerator"

    files: ["xcodegeneratorplugin.cpp"]

    Group {
        name: "Xcode generator"
        files: [
            "xcodeframeworksbuildphase.cpp",
            "xcodeframeworksbuildphase.h",
            "xcodegenerator.cpp",
            "xcodegenerator.h",
            "xcodegeneratorutils.cpp",
            "xcodegeneratorutils.h",
            "xcodeschemesvisitor.cpp",
            "xcodeschemesvisitor.h",
            "xcodebuildsettingmapping.cpp",
            "xcodebuildsettingmapping.h",
            "xcodesourcesbuildphase.cpp",
            "xcodesourcesbuildphase.h",
        ]
    }

    cpp.includePaths: base.concat(["."])
}
