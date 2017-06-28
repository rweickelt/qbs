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

#include "xcbuildconfiguration.h"
#include "pbxfilereference.h"
#include "pbxproject.h"
#include "pbxtarget.h"
#include "xcconfigurationlist.h"
#include "xcconfigurationlist_p.h"

#include <tools/stlutils.h>

using namespace qbs::Internal;

class XCBuildConfigurationPrivate
{
public:
    std::weak_ptr<XCConfigurationList> parent;
    std::string name;
    std::map<std::string, PBXObjectValue> buildSettings;
    std::shared_ptr<PBXFileReference> baseConfiguration;
};

XCBuildConfiguration::XCBuildConfiguration(const std::shared_ptr<XCConfigurationList> &list)
    : d(std::make_unique<XCBuildConfigurationPrivate>())
{
    d->parent = list;
}

XCBuildConfiguration::~XCBuildConfiguration() = default;

std::string XCBuildConfiguration::buildSettingKey(
    const std::string &key, const std::string &condition)
{
    return !condition.empty() ? key + "[" + condition + "]" : key;
}

std::string XCBuildConfiguration::isa() const
{
    return "XCBuildConfiguration";
}

PBXObjectMap XCBuildConfiguration::toMap() const
{
    PBXObjectMap self = PBXObject::toMap();
    if (d->baseConfiguration)
        self.insert(
            {PBXObjectIdentifier{"baseConfigurationReference"},
             d->baseConfiguration->identifier()});
    self.insert({PBXObjectIdentifier{"buildSettings"}, d->buildSettings});
    self.insert({PBXObjectIdentifier{"name"}, d->name});
    return self;
}

std::string XCBuildConfiguration::name() const
{
    return d->name;
}

void XCBuildConfiguration::setName(const std::string &name)
{
    d->name = name;
}

std::shared_ptr<PBXFileReference> XCBuildConfiguration::baseConfigurationReference() const
{
    return d->baseConfiguration;
}

void XCBuildConfiguration::setBaseConfigurationReference(
    const std::shared_ptr<PBXFileReference> &reference)
{
    d->baseConfiguration = reference;
}

PBXObjectValue XCBuildConfiguration::buildSetting(const std::string &key) const
{
    auto it = d->buildSettings.find(key);
    if (it != d->buildSettings.cend())
        return it->second;
    return {};
}

PBXObjectValue XCBuildConfiguration::buildSetting(
    const std::string &key, const std::string &condition) const
{
    return buildSetting(buildSettingKey(key, condition));
}

void XCBuildConfiguration::setBuildSetting(const std::string &key, const PBXObjectValue &value)
{
    d->buildSettings.insert({key, value});
}

void XCBuildConfiguration::setBuildSetting(
    const std::string &key, const std::string &condition, const PBXObjectValue &value)
{
    d->buildSettings.insert({buildSettingKey(key, condition), value});
}

std::string XCBuildConfiguration::comment() const
{
    return name();
}

std::vector<char> XCBuildConfiguration::hashData() const
{
    auto data = PBXObject::hashData();
    if (auto configurationList = d->parent.lock()) {
        if (auto target = std::dynamic_pointer_cast<const PBXTarget>(
                configurationList->d->parent.lock())) {
            const auto targetPrefix = target->name() + ":";
            data << std::vector<char>(targetPrefix.cbegin(), targetPrefix.cend());
        } else if (
            auto project = std::dynamic_pointer_cast<const PBXProject>(
                configurationList->d->parent.lock())) {
            const auto projectPrefix = project->name() + ":";
            data << std::vector<char>(projectPrefix.cbegin(), projectPrefix.cend());
        }
    }
    const auto sname = name();
    data << std::vector<char>(sname.cbegin(), sname.cend());
    return data;
}
