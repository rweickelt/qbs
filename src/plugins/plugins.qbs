Project {
    name: "qbs plugins"
    references: [
        "generator/graphviz/graphviz.qbs",
        "generator/clangcompilationdb/clangcompilationdb.qbs",
        "generator/makefilegenerator/makefilegenerator.qbs",
        "generator/visualstudio/visualstudio.qbs",
        "generator/iarew/iarew.qbs",
        "generator/keiluv/keiluv.qbs",
        "generator/xcode/xcode.qbs",
        "scanner/cpp/cpp.qbs",
        "scanner/qt-moc/qt-moc.qbs",
        "scanner/qt/qt.qbs"
    ]
}
