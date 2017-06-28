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

#include "pbxshellscriptbuildphase.h"

class PBXShellScriptBuildPhasePrivate
{
public:
    std::string name;
    std::vector<std::string> inputPaths;
    std::vector<std::string> outputPaths;
    std::string shellPath = "/bin/sh";
    std::string shellScript;
    bool showEnvironmentVariablesInBuildLog = true;
    bool alwaysOutOfDate = false;
};

PBXShellScriptBuildPhase::PBXShellScriptBuildPhase(const std::shared_ptr<PBXTarget> &parent)
    : PBXBuildPhase(parent)
    , d(std::make_unique<PBXShellScriptBuildPhasePrivate>())
{}

PBXShellScriptBuildPhase::~PBXShellScriptBuildPhase() = default;

std::vector<std::string> PBXShellScriptBuildPhase::inputPaths() const
{
    return d->inputPaths;
}

void PBXShellScriptBuildPhase::setInputPaths(const std::vector<std::string> &inputPaths)
{
    d->inputPaths = inputPaths;
}

std::vector<std::string> PBXShellScriptBuildPhase::outputPaths() const
{
    return d->outputPaths;
}

void PBXShellScriptBuildPhase::setOutputPaths(const std::vector<std::string> &outputPaths)
{
    d->outputPaths = outputPaths;
}

std::string PBXShellScriptBuildPhase::shellPath() const
{
    return d->shellPath;
}

void PBXShellScriptBuildPhase::setShellPath(const std::string &shellPath)
{
    d->shellPath = shellPath;
}

std::string PBXShellScriptBuildPhase::shellScript() const
{
    return d->shellScript;
}

void PBXShellScriptBuildPhase::setShellScript(const std::string &shellScript)
{
    d->shellScript = shellScript;
}

std::string PBXShellScriptBuildPhase::name() const
{
    return d->name;
}

void PBXShellScriptBuildPhase::setName(const std::string &name)
{
    d->name = name;
}

bool PBXShellScriptBuildPhase::showEnvironmentVariablesInBuildLog() const
{
    return d->showEnvironmentVariablesInBuildLog;
}

void PBXShellScriptBuildPhase::setShowEnvironmentVariablesInBuildLog(
    bool showEnvironmentVariablesInBuildLog)
{
    d->showEnvironmentVariablesInBuildLog = showEnvironmentVariablesInBuildLog;
}

bool PBXShellScriptBuildPhase::alwaysOutOfDate() const
{
    return d->alwaysOutOfDate;
}

void PBXShellScriptBuildPhase::setAlwaysOutOfDate(bool alwaysOutOfDate)
{
    d->alwaysOutOfDate = alwaysOutOfDate;
}

std::string PBXShellScriptBuildPhase::isa() const
{
    return "PBXShellScriptBuildPhase";
}

PBXObjectMap PBXShellScriptBuildPhase::toMap() const
{
    PBXObjectMap self = PBXBuildPhase::toMap();
    if (!d->name.empty())
        self.insert({PBXObjectIdentifier{"name"}, d->name});
    self.insert({PBXObjectIdentifier{"inputPaths"}, PBXObjectValue(d->inputPaths)});
    self.insert({PBXObjectIdentifier{"outputPaths"}, PBXObjectValue(d->outputPaths)});
    self.insert({PBXObjectIdentifier{"shellPath"}, d->shellPath});
    self.insert({PBXObjectIdentifier{"shellScript"}, d->shellScript});
    if (!d->showEnvironmentVariablesInBuildLog)
        self.insert(
            {PBXObjectIdentifier{"showEnvVarsInLog"},
             PBXObjectValue(uint64_t(d->showEnvironmentVariablesInBuildLog ? 1 : 0))});
    if (d->alwaysOutOfDate)
        self.insert({PBXObjectIdentifier{"alwaysOutOfDate"}, PBXObjectValue(uint64_t(1))});
    return self;
}

std::string PBXShellScriptBuildPhase::comment() const
{
    return name();
}
