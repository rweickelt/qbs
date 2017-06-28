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

#include "xcscheme.h"

#include "../pbx/pbxobject.h"
#include "../pbx/pbxproject.h"
#include "../pbx/pbxtarget.h"

class XCSchemePrivate
{
public:
    std::weak_ptr<PBXProject> project;
    std::weak_ptr<PBXTarget> target;
    bool isRunnable = false;
    bool parallelizeBuildables = true;
    bool buildImplicitDependencies = true;
    std::string customExecutableFilePath;
    std::map<std::string, std::string> runEnvironment;
};

XCScheme::XCScheme()
    : d(std::make_unique<XCSchemePrivate>())
{}

XCScheme::~XCScheme() = default;

std::weak_ptr<PBXProject> XCScheme::project() const
{
    return d->project;
}

void XCScheme::setProject(const std::weak_ptr<PBXProject> &project)
{
    d->project = project;
}

std::weak_ptr<PBXTarget> XCScheme::target() const
{
    return d->target;
}

void XCScheme::setTarget(const std::weak_ptr<PBXTarget> &target)
{
    d->target = target;
}

bool XCScheme::isRunnable() const
{
    return d->isRunnable;
}

void XCScheme::setRunnable(bool runnable)
{
    d->isRunnable = runnable;
}

bool XCScheme::parallelizeBuildables() const
{
    return d->parallelizeBuildables;
}

void XCScheme::setParallelizeBuildables(bool parallelize)
{
    d->parallelizeBuildables = parallelize;
}

bool XCScheme::buildImplicitDependencies() const
{
    return d->buildImplicitDependencies;
}

void XCScheme::setBuildImplicitDependencies(bool build)
{
    d->buildImplicitDependencies = build;
}

std::string XCScheme::customExecutableFilePath() const
{
    return d->customExecutableFilePath;
}

void XCScheme::setCustomExecutableFilePath(const std::string &customExecutableFilePath)
{
    d->customExecutableFilePath = customExecutableFilePath;
}

std::map<std::string, std::string> XCScheme::runEnvironment() const
{
    return d->runEnvironment;
}

void XCScheme::setRunEnvironment(const std::map<std::string, std::string> &env)
{
    d->runEnvironment = env;
}
