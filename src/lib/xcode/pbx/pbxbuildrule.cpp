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

#include "pbxbuildrule.h"
#include "pbxnativetarget.h"

#include <tools/hostosinfo.h>
#include <tools/shellutils.h>
#include <tools/stlutils.h>

using namespace qbs::Internal;

class PBXBuildRulePrivate
{
public:
    std::weak_ptr<PBXNativeTarget> parent;
    std::string compilerSpec = "com.apple.compilers.proxy.script";
    std::string name;
    std::string filePatterns;
    std::string fileType = "pattern.proxy";
    std::map<std::string, std::vector<std::string>> outputFiles;
    std::string script;
    bool editable = true;
    bool runOncePerArchitecture = true;
};

PBXBuildRule::PBXBuildRule(const std::shared_ptr<PBXNativeTarget> &parent)
    : d(std::make_unique<PBXBuildRulePrivate>())
{
    d->parent = parent;
}

PBXBuildRule::~PBXBuildRule() = default;

std::string PBXBuildRule::isa() const
{
    return "PBXBuildRule";
}

PBXObjectMap PBXBuildRule::toMap() const
{
    PBXObjectMap self = PBXObject::toMap();
    self.insert({PBXObjectIdentifier{"compilerSpec"}, d->compilerSpec});
    if (!d->filePatterns.empty())
        self.insert({PBXObjectIdentifier{"filePatterns"}, d->filePatterns});
    self.insert({PBXObjectIdentifier{"fileType"}, d->fileType});
    self.insert({PBXObjectIdentifier{"isEditable"}, PBXObjectValue::fromBool(d->editable)});
    if (!d->name.empty())
        self.insert({PBXObjectIdentifier{"name"}, d->name});
    self.insert({PBXObjectIdentifier{"script"}, d->script});
    if (!d->runOncePerArchitecture)
        self.insert({PBXObjectIdentifier{"runOncePerArchitecture"}, PBXObjectValue(uint64_t(0))});

    const auto outputFilePaths = [&]() {
        std::vector<std::string> keys;
        for (const auto &it : d->outputFiles)
            keys.push_back(it.first);
        return keys;
    }();
    self.insert({PBXObjectIdentifier{"outputFiles"}, PBXObjectValue(outputFilePaths)});

    std::vector<std::string> outputFilesCompilerFlags;
    outputFilesCompilerFlags.reserve(outputFilePaths.size());
    for (const auto &outputFilePath : outputFilePaths) {
        outputFilesCompilerFlags.push_back(
            qbs::Internal::shellQuote(
                compilerFlags(outputFilePath), qbs::Internal::HostOsInfo::HostOsMacos));
    }

    return self;
}

std::vector<char> PBXBuildRule::hashData() const
{
    auto data = PBXObject::hashData();
    data << std::vector<char>(d->name.cbegin(), d->name.cend());
    for (const auto &it : d->outputFiles)
        data << std::vector<char>(it.first.cbegin(), it.first.cend());
    return data;
}

std::string PBXBuildRule::name() const
{
    return d->name;
}

void PBXBuildRule::setName(const std::string &name)
{
    d->name = name;
}

bool PBXBuildRule::isEditable() const
{
    return d->editable;
}

void PBXBuildRule::setEditable(bool editable)
{
    d->editable = editable;
}

std::string PBXBuildRule::compilerSpec() const
{
    return d->compilerSpec;
}

void PBXBuildRule::setCompilerSpec(const std::string &compilerSpec)
{
    d->compilerSpec = compilerSpec;
}

std::string PBXBuildRule::script() const
{
    return d->script;
}

void PBXBuildRule::setScript(const std::string &sourceCode)
{
    d->script = sourceCode;
}

bool PBXBuildRule::runOncePerArchitecture() const
{
    return d->runOncePerArchitecture;
}

void PBXBuildRule::setRunOncePerArchitecture(bool runOncePerArchitecture)
{
    d->runOncePerArchitecture = runOncePerArchitecture;
}

void PBXBuildRule::addOutputFile(
    const std::string &filePath, const std::vector<std::string> &compilerFlags)
{
    d->outputFiles.insert({filePath, compilerFlags});
}

std::vector<std::string> PBXBuildRule::compilerFlags(const std::string &outputFilePath) const
{
    auto it = d->outputFiles.find(outputFilePath);
    if (it != d->outputFiles.cend())
        return it->second;
    return {};
}

bool PBXBuildRule::containsOutputFile(const std::string &filePath)
{
    return d->outputFiles.find(filePath) != d->outputFiles.cend();
}

void PBXBuildRule::removeOutputFile(const std::string &filePath)
{
    auto it = d->outputFiles.find(filePath);
    if (it != d->outputFiles.end())
        d->outputFiles.erase(it);
}

std::string PBXBuildRule::filePatterns() const
{
    return d->filePatterns;
}

void PBXBuildRule::setFilePatterns(const std::string &filePatterns)
{
    setFileType("pattern.proxy");
    d->filePatterns = filePatterns;
}

std::string PBXBuildRule::fileType() const
{
    return d->fileType;
}

void PBXBuildRule::setFileType(const std::string &fileType)
{
    d->fileType = fileType;
}
