import qbs
import qbs.Utilities

QbsAutotest {
    testName: "blackbox-xcodegen"

    Depends { name: "qbs_app" }
    Depends { name: "qbs-setup-toolchains" }
    Depends { name: "qbsxcode" }

    Group {
        name: "testdata"
        prefix: "testdata-xcodegen/"
        files: ["**/*"]
        fileTags: []
    }

    files: [
        "../shared.h",
        "tst_blackboxbase.cpp",
        "tst_blackboxbase.h",
        "tst_xcodegen.cpp",
        "tst_xcodegen.h"
    ]
    cpp.defines: base.concat(["SRCDIR=" + Utilities.cStringQuote(path)])
}
