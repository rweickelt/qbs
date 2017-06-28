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

#include "xcconfigurationlist.h"
#include "pbxproject.h"
#include "pbxtarget.h"
#include "xcbuildconfiguration.h"
#include "xcconfigurationlist_p.h"

#include <tools/stlutils.h>

using namespace qbs::Internal;

XCConfigurationList::XCConfigurationList(const std::shared_ptr<const PBXProject> &parent)
    : d(std::make_unique<XCConfigurationListPrivate>())
{
    d->parent = parent;
}

XCConfigurationList::XCConfigurationList(const std::shared_ptr<const PBXTarget> &parent)
    : d(std::make_unique<XCConfigurationListPrivate>())
{
    d->parent = parent;
}

XCConfigurationList::~XCConfigurationList() = default;

std::string XCConfigurationList::isa() const
{
    return "XCConfigurationList";
}

PBXObjectMap XCConfigurationList::toMap() const
{
    PBXObjectMap self = PBXObject::toMap();

    std::vector<PBXObjectValue> buildConfigurationReferences;
    buildConfigurationReferences.reserve(d->buildConfigurations.size());
    for (const auto &configuration : d->buildConfigurations)
        buildConfigurationReferences.emplace_back(configuration->identifier());
    self.insert({PBXObjectIdentifier{"buildConfigurations"}, buildConfigurationReferences});

    if (auto defaultBuildConfiguration = d->defaultBuildConfiguration.lock()) {
        self.insert(
            {PBXObjectIdentifier{"defaultConfigurationIsVisible"}, PBXObjectValue(int64_t(0))});
        self.insert(
            {PBXObjectIdentifier{"defaultConfigurationName"}, defaultBuildConfiguration->name()});
    }

    return self;
}

std::vector<std::shared_ptr<XCBuildConfiguration>> XCConfigurationList::buildConfigurations() const
{
    return d->buildConfigurations;
}

std::shared_ptr<XCBuildConfiguration> XCConfigurationList::addBuildConfiguration(
    const std::string &name)
{
    for (const auto &config : d->buildConfigurations) {
        if (config->name() == name)
            return config;
    }

    auto buildConfiguration = std::make_shared<XCBuildConfiguration>(
        std::static_pointer_cast<XCConfigurationList>(shared_from_this()));
    buildConfiguration->setName(name);
    d->buildConfigurations.push_back(buildConfiguration);
    return buildConfiguration;
}

void XCConfigurationList::removeBuildConfiguration(const std::string &name)
{
    auto it = std::find_if(
        d->buildConfigurations.cbegin(),
        d->buildConfigurations.cend(),
        [&name](const std::shared_ptr<XCBuildConfiguration> &config) {
            return config->name() == name;
        });

    if (it != d->buildConfigurations.cend()) {
        if (d->defaultBuildConfiguration.lock() == *it)
            d->defaultBuildConfiguration.reset();
        d->buildConfigurations.erase(it);
    }
}

void XCConfigurationList::setDefaultBuildConfiguration(const std::string &name)
{
    for (const auto &configuration : d->buildConfigurations) {
        if (configuration->name() == name) {
            d->defaultBuildConfiguration = configuration;
            break;
        }
    }
}

std::string XCConfigurationList::comment() const
{
    std::string parentIsa;
    std::string parentName;

    if (auto target = std::dynamic_pointer_cast<const PBXTarget>(d->parent.lock())) {
        parentIsa = target->isa();
        parentName = target->name();
    } else if (auto project = std::dynamic_pointer_cast<const PBXProject>(d->parent.lock())) {
        parentIsa = project->isa();
        parentName = project->name();
    }

    return "Build configuration list for " + parentIsa + " \"" + parentName + "\"";
}

std::vector<char> XCConfigurationList::hashData() const
{
    auto data = PBXObject::hashData();
    if (auto target = std::dynamic_pointer_cast<const PBXTarget>(d->parent.lock())) {
        const auto targetName = target->name();
        data << std::vector<char>(targetName.cbegin(), targetName.cend());
    } else if (auto project = std::dynamic_pointer_cast<const PBXProject>(d->parent.lock())) {
        const auto projectName = project->name();
        data << std::vector<char>(projectName.cbegin(), projectName.cend());
    }
    return data;
}
