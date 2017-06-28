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

#include "pbxtarget.h"
#include "pbxfilereference.h"
#include "pbxframeworksbuildphase.h"
#include "pbxproject.h"
#include "pbxsourcesbuildphase.h"
#include "pbxtargetdependency.h"
#include "xcbuildconfiguration.h"
#include "xcconfigurationlist.h"

#include <tools/stlutils.h>

using namespace qbs::Internal;

class PBXTargetPrivate
{
public:
    std::weak_ptr<PBXProject> parent;
    std::string name;
    std::string productName;
    PBX::PBXProductType productType;
    std::shared_ptr<XCConfigurationList> configurationList;
    std::shared_ptr<PBXFrameworksBuildPhase> frameworksBuildPhase;
    std::shared_ptr<PBXSourcesBuildPhase> sourcesBuildPhase;
    std::vector<std::shared_ptr<PBXBuildPhase>> additionalBuildPhases;
    std::weak_ptr<PBXFileReference> productReference;
    std::vector<std::shared_ptr<PBXTargetDependency>> targetDependencies;
};

PBXTarget::PBXTarget(const std::shared_ptr<PBXProject> &parent)
    : d(std::make_unique<PBXTargetPrivate>())
{
    d->parent = parent;
}

PBXTarget::~PBXTarget() = default;

PBXObjectMap PBXTarget::toMap() const
{
    PBXObjectMap self = PBXObject::toMap();
    self.insert({PBXObjectIdentifier{"name"}, name()});
    self.insert({PBXObjectIdentifier{"productName"}, productName()});
    if (!productType().empty())
        self.insert({PBXObjectIdentifier{"productType"}, productType()});
    self.insert(
        {PBXObjectIdentifier{"buildConfigurationList"}, buildConfigurationList()->identifier()});

    const auto phases = buildPhases();
    std::vector<PBXObjectValue> buildPhaseReferences;
    buildPhaseReferences.reserve(phases.size());
    for (const auto &buildPhase : phases)
        buildPhaseReferences.emplace_back(buildPhase->identifier());
    self.insert({PBXObjectIdentifier{"buildPhases"}, buildPhaseReferences});

    std::vector<PBXObjectValue> targetDependencyReferences;
    targetDependencyReferences.reserve(d->targetDependencies.size());
    for (const auto &dependency : d->targetDependencies)
        targetDependencyReferences.emplace_back(dependency->identifier());
    self.insert({PBXObjectIdentifier{"dependencies"}, targetDependencyReferences});

    if (auto productReference = d->productReference.lock())
        self.insert({PBXObjectIdentifier{"productReference"}, productReference->identifier()});

    return self;
}

std::string PBXTarget::name() const
{
    return d->name;
}

void PBXTarget::setName(const std::string &name)
{
    d->name = name;
}

std::string PBXTarget::productName() const
{
    return d->productName;
}

void PBXTarget::setProductName(const std::string &productName)
{
    d->productName = productName;
}

PBX::PBXProductType PBXTarget::productType() const
{
    return d->productType;
}

void PBXTarget::setProductType(PBX::PBXProductType productType)
{
    d->productType = std::move(productType);
}

std::shared_ptr<XCConfigurationList> PBXTarget::buildConfigurationList() const
{
    if (!d->configurationList) {
        auto self = std::static_pointer_cast<const PBXTarget>(shared_from_this());
        d->configurationList = std::make_shared<XCConfigurationList>(self);
    }
    return d->configurationList;
}

std::vector<std::shared_ptr<PBXTargetDependency>> &PBXTarget::targetDependencies()
{
    return d->targetDependencies;
}

PBXObjectValue PBXTarget::buildSetting(
    const std::string &key, const std::string &buildConfigurationName)
{
    for (const auto &configuration : buildConfigurationList()->buildConfigurations()) {
        if (configuration->name() == buildConfigurationName)
            return configuration->buildSetting(key);
    }

    return {};
}

void PBXTarget::setBuildSetting(
    const std::string &key, const PBXObjectValue &value, const std::string &buildConfigurationName)
{
    for (auto &configuration : buildConfigurationList()->buildConfigurations()) {
        if (configuration->name() == buildConfigurationName) {
            configuration->setBuildSetting(key, value);
            break;
        }
    }
}

void PBXTarget::setBuildSetting(const std::string &key, const PBXObjectValue &value)
{
    for (auto &configuration : buildConfigurationList()->buildConfigurations())
        configuration->setBuildSetting(key, value);
}

std::vector<std::shared_ptr<PBXBuildPhase>> PBXTarget::buildPhases() const
{
    std::vector<std::shared_ptr<PBXBuildPhase>> phases;
    phases.push_back(defaultSourceCodeBuildPhase());
    phases.push_back(defaultFrameworksBuildPhase());
    std::copy(
        std::begin(d->additionalBuildPhases),
        std::end(d->additionalBuildPhases),
        std::back_inserter(phases));
    return phases;
}

void PBXTarget::addBuildPhase(const std::shared_ptr<PBXBuildPhase> &buildPhase)
{
    if (!qbs::Internal::contains(d->additionalBuildPhases, buildPhase))
        d->additionalBuildPhases.push_back(buildPhase);
}

std::shared_ptr<PBXBuildPhase> PBXTarget::defaultFrameworksBuildPhase() const
{
    if (!d->frameworksBuildPhase) {
        auto self = std::static_pointer_cast<const PBXTarget>(shared_from_this());
        d->frameworksBuildPhase = std::make_shared<PBXFrameworksBuildPhase>(self);
    }
    return d->frameworksBuildPhase;
}

std::shared_ptr<PBXBuildPhase> PBXTarget::defaultSourceCodeBuildPhase() const
{
    if (!d->sourcesBuildPhase) {
        auto self = std::static_pointer_cast<const PBXTarget>(shared_from_this());
        d->sourcesBuildPhase = std::make_shared<PBXSourcesBuildPhase>(self);
    }
    return d->sourcesBuildPhase;
}

std::string PBXTarget::comment() const
{
    return name();
}

std::vector<char> PBXTarget::hashData() const
{
    auto hashData = PBXObject::hashData();
    hashData << std::vector<char>(d->name.cbegin(), d->name.cend());
    return hashData;
}

const std::weak_ptr<PBXFileReference> PBXTarget::productReference() const
{
    return d->productReference;
}

void PBXTarget::setProductReference(const std::shared_ptr<PBXFileReference> &productReference)
{
    d->productReference = productReference;
}
