/****************************************************************************
**
** Copyright (C) 2018 The Qt Company Ltd.
** Contact: https://www.qt.io/licensing/
**
** This file is part of Qbs.
**
** $QT_BEGIN_LICENSE:LGPL$
** Commercial License Usage
** Licensees holding valid commercial Qt licenses may use this file in
** accordance with the commercial license agreement provided with the
** Software or, alternatively, in accordance with the terms contained in
** a written agreement between you and The Qt Company. For licensing terms
** and conditions see https://www.qt.io/terms-conditions. For further
** information use the contact form at https://www.qt.io/contact-us.
**
** GNU Lesser General Public License Usage
** Alternatively, this file may be used under the terms of the GNU Lesser
** General Public License version 3 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL3 included in the
** packaging of this file. Please review the following information to
** ensure the GNU Lesser General Public License version 3 requirements
** will be met: https://www.gnu.org/licenses/lgpl-3.0.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 2.0 or (at your option) the GNU General
** Public license version 3 or any later version approved by the KDE Free
** Qt Foundation. The licenses are as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL2 and LICENSE.GPL3
** included in the packaging of this file. Please review the following
** information to ensure the GNU General Public License requirements will
** be met: https://www.gnu.org/licenses/gpl-2.0.html and
** https://www.gnu.org/licenses/gpl-3.0.html.
**
** $QT_END_LICENSE$
**
****************************************************************************/

#include "pbxfiletype.h"

#include <map>

#include <tools/stlutils.h>
#include <tools/stringutils.h>

std::string PBXFileType::typeForFileExtension(const std::string &fileExtension)
{
    // From DevToolsCore.framework's Resources, see *.pbfilespec
    static const std::map<std::string, std::string> map{
        {"a", "archive.ar"},
        {"app", "wrapper.application"},
        {"bundle", "wrapper.plug-in"},
        //{"bundle", "compiled.mach-o.bundle"},
        {"c", "sourcecode.c"},
        {"C", "sourcecode.cpp.cpp"},
        {"class", "compiled.javaclass"},
        {"cc", "sourcecode.cpp.cpp"},
        {"cpp", "sourcecode.cpp.cpp"},
        {"css", "text.css"},
        {"cxx", "sourcecode.cpp.cpp"},
        {"c++", "sourcecode.cpp.cpp"},
        {"dsym", "wrapper.dsym"},
        {"dSYM", "wrapper.dsym"},
        {"dylib", "compiled.mach-o.dylib"},
        {"framework", "wrapper.framework"},
        {"h", "sourcecode.c.h"},
        {"H", "sourcecode.c.h"},
        {"hpp", "sourcecode.c.h"},
        {"htm", "text.html"},
        {"html", "text.html"},
        {"hxx", "sourcecode.c.h"},
        {"h++", "sourcecode.c.h"},
        {"iconset", "folder.iconset"},
        {"icns", "image.icns"},
        {"ico", "image.ico"},
        {"jar", "archive.jar"},
        {"java", "sourcecode.java"},
        {"js", "sourcecode.javascript"},
        {"m", "sourcecode.c.objc"},
        {"mm", "sourcecode.cpp.objcpp"},
        {"php", "text.script.php"},
        {"pl", "text.script.perl"},
        {"plist", "text.plist.xml"},
        {"py", "text.script.python"},
        {"rb", "text.script.ruby"},
        {"s", "sourcecode.asm"},
        {"sh", "text.script"},
        {"storyboard", "file.storyboard"},
        {"swift", "sourcecode.swift"},
        {"xcassets", "folder.assetcatalog"},
        {"xib", "file.xib"},
        {"xml", "text.xml"},
    };
    const auto it = map.find(fileExtension);
    if (it != map.cend())
        return it->second;
    return "text";
}

std::string PBXFileType::typeForFilePath(const std::string &filePath)
{
    if (filePath.ends_with("Info.plist"))
        return "text.plist.info";

    const auto pos = filePath.find_last_of('.');
    return typeForFileExtension(
        pos != std::string::npos ? filePath.substr(pos + 1) : std::string());
}

bool PBXFileType::isBuildableFileType(const std::string &fileType)
{
    static const std::vector<std::string> buildableFileTypes{
        "sourcecode.c",
        "sourcecode.cpp.cpp",
        "sourcecode.c.objc",
        "sourcecode.cpp.objcpp",
        "sourcecode.asm",
        "sourcecode.swift",
        "file.xib",
        "file.storyboard",
        "folder.assetcatalog",
        "folder.iconset"};
    return qbs::Internal::contains(buildableFileTypes, fileType);
}
