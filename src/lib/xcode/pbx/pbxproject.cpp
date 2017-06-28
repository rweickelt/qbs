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

#include "pbxproject.h"
#include "pbxbuildfile.h"
#include "pbxbuildphase.h"
#include "pbxbuildrule.h"
#include "pbxgroup.h"
#include "pbxnativetarget.h"
#include "pbxtarget.h"
#include "pbxtargetdependency.h"
#include "xcbuildconfiguration.h"
#include "xcconfigurationlist.h"

#include <tools/stlutils.h>

using namespace qbs::Internal;

static const std::string kClassPrefixAttribute = "CLASSPREFIX";
static const std::string kLastUpgradeCheckAttribute = "LastUpgradeCheck";
static const std::string kOrganizationNameAttribute = "ORGANIZATIONNAME";
static const std::string kTargetAttributesAttribute = "TargetAttributes";

class PBXProjectPrivate
{
public:
    std::string name;
    std::string projectAbsolutePath;
    std::string projectDirPath;
    std::string projectRoot;
    std::shared_ptr<PBXGroup> frameworksRefGroup;
    std::shared_ptr<PBXGroup> productRefGroup = nullptr;
    std::vector<std::shared_ptr<PBXTarget>> targets;
    std::shared_ptr<XCConfigurationList> configurationList;
    std::map<std::string, PBXObjectValue> attributes;

    PBXObjectMap targetAttributesMap() const;
    void setTargetAttributesMap(const PBXObjectMap &map);
};

std::shared_ptr<PBXProject> PBXProject::createWithPath(const std::string &projectAbsolutePath)
{
    struct make_shared_enabler : public PBXProject
    {};
    auto p = std::make_shared<make_shared_enabler>();
    p->init(projectAbsolutePath);
    return p;
}

std::shared_ptr<PBXTargetDependency> PBXProject::createTargetDependency()
{
    return PBXTargetDependency::create(std::static_pointer_cast<PBXProject>(shared_from_this()));
}

void PBXProject::init(const std::string &projectAbsolutePath)
{
    d->projectAbsolutePath = projectAbsolutePath;
    d->configurationList = std::make_shared<XCConfigurationList>(
        std::static_pointer_cast<PBXProject>(shared_from_this()));

    d->frameworksRefGroup = std::make_shared<PBXGroup>(rootGroup());
    d->frameworksRefGroup->setName("Frameworks");

    d->productRefGroup = std::make_shared<PBXGroup>(rootGroup());
    d->productRefGroup->setName("Products");
    d->productRefGroup->setSourceTree(PBX::PBXSourceTree::Group);
}

PBXProject::PBXProject()
    : d(std::make_unique<PBXProjectPrivate>())
{}

PBXProject::~PBXProject() = default;

std::string PBXProject::isa() const
{
    return "PBXProject";
}

PBXObjectMap PBXProject::toMap() const
{
    // HACK: Make sure "Frameworks", "Products" groups are always at the bottom
    rootGroup()->removeItem(d->frameworksRefGroup);
    rootGroup()->removeItem(d->productRefGroup);
    rootGroup()->addItem(d->frameworksRefGroup);
    rootGroup()->addItem(d->productRefGroup);

    static const auto knownRegions = std::vector<std::string>{"en"};

    PBXObjectMap self = PBXObject::toMap();
    self.insert({PBXObjectIdentifier{"attributes"}, d->attributes});
    self.insert(
        {PBXObjectIdentifier{"buildConfigurationList"}, buildConfigurationList()->identifier()});
    self.insert({PBXObjectIdentifier{"compatibilityVersion"}, PBXObjectValue("Xcode 3.2")});
    self.insert({PBXObjectIdentifier{"developmentRegion"}, PBXObjectValue("English")});
    self.insert({PBXObjectIdentifier{"hasScannedForEncodings"}, PBXObjectValue("1")});
    self.insert({PBXObjectIdentifier{"knownRegions"}, PBXObjectValue(knownRegions)});
    self.insert({PBXObjectIdentifier{"mainGroup"}, rootGroup()->identifier()});
    self.insert({PBXObjectIdentifier{"productRefGroup"}, productRefGroup()->identifier()});
    self.insert({PBXObjectIdentifier{"projectDirPath"}, d->projectDirPath});
    //    self.insert({ PBXObjectIdentifier { "projectReferences" },
    //                  std::vector<PBXObjectValue> { }); // array of map { ProductGroup:, ProjectRef: }?
    self.insert({PBXObjectIdentifier{"projectRoot"}, d->projectRoot});

    std::vector<PBXObjectValue> targetIdentifiers;
    targetIdentifiers.reserve(d->targets.size());
    for (const auto &target : d->targets)
        targetIdentifiers.emplace_back(target->identifier());
    self.insert({PBXObjectIdentifier{"targets"}, targetIdentifiers});

    return self;
}

std::string PBXProject::comment() const
{
    return "Project object";
}

std::vector<char> PBXProject::hashData() const
{
    auto data = PBXContainer::hashData();
    data << std::vector<char>(d->name.cbegin(), d->name.cend());
    return data;
}

std::shared_ptr<PBXGroup> PBXProject::productRefGroup() const
{
    return d->productRefGroup;
}

std::shared_ptr<PBXGroup> PBXProject::frameworksRefGroup() const
{
    return d->frameworksRefGroup;
}

std::vector<std::shared_ptr<PBXTarget>> PBXProject::targets() const
{
    return d->targets;
}

std::shared_ptr<PBXTarget> PBXProject::targetNamed(const std::string &targetName) const
{
    for (auto target : d->targets) {
        if (target->name() == targetName)
            return target;
    }

    return nullptr;
}

void PBXProject::addTarget(const std::shared_ptr<PBXTarget> &target)
{
    d->targets.push_back(target);
}

std::string PBXProject::name() const
{
    return d->name;
}

void PBXProject::setName(const std::string &name)
{
    d->name = name;
}

std::map<std::string, PBXObjectValue> PBXProject::attributes() const
{
    return d->attributes;
}

void PBXProject::setAttributes(const std::map<std::string, PBXObjectValue> &attributes)
{
    d->attributes = attributes;
}

PBXObjectValue PBXProject::attribute(const std::string &name) const
{
    return d->attributes[name];
}

void PBXProject::setAttribute(const std::string &name, const PBXObjectValue &value)
{
    d->attributes[name] = value;
}

void PBXProject::removeAttribute(const std::string &name)
{
    auto it = d->attributes.find(name);
    if (it != d->attributes.end())
        d->attributes.erase(it);
}

PBXProject::Version PBXProject::lastUpgradeCheck() const
{
    const auto s = d->attributes[kLastUpgradeCheckAttribute].get<std::string>().substr(0, 3);
    Version v;
    if (s.size() >= 2)
        v.major = static_cast<int>(strtol(s.substr(0, 2).data(), nullptr, 10));
    if (s.size() >= 3)
        v.minor = static_cast<int>(strtol(s.substr(2, 1).data(), nullptr, 10));
    return v;
}

void PBXProject::setLastUpgradeCheck(const PBXProject::Version &version)
{
    const int major = std::max(0, std::min(version.major, 99));
    const int minor = std::max(0, std::min(version.minor, 9));
    d->attributes.at(kLastUpgradeCheckAttribute) = (major < 10 ? "0" : "") + std::to_string(major)
                                                   + std::to_string(minor) + std::to_string(0);
}

std::string PBXProject::classPrefix() const
{
    auto it = d->attributes.find(kClassPrefixAttribute);
    if (it != d->attributes.cend())
        return (*it).second.get<std::string>();
    return {};
}

void PBXProject::setClassPrefix(const std::string &classPrefix)
{
    d->attributes[kClassPrefixAttribute] = classPrefix;
}

std::string PBXProject::organizationName() const
{
    auto it = d->attributes.find(kOrganizationNameAttribute);
    if (it != d->attributes.cend())
        return (*it).second.get<std::string>();
    return {};
}

void PBXProject::setOrganizationName(const std::string &organizationName)
{
    d->attributes[kOrganizationNameAttribute] = organizationName;
}

PBXObjectMap PBXProjectPrivate::targetAttributesMap() const
{
    const auto it = attributes.find(kTargetAttributesAttribute);
    if (it != attributes.cend())
        return it->second.get<PBXObjectMap>();
    return {};
}

void PBXProjectPrivate::setTargetAttributesMap(const PBXObjectMap &map)
{
    attributes[kTargetAttributesAttribute] = map;
}

PBXObjectMap PBXProject::targetAttributes(const std::shared_ptr<PBXTarget> &target) const
{
    const auto map = d->targetAttributesMap();
    auto it = map.find(target->identifier().toString());
    if (it != map.cend())
        return it->second.get<PBXObjectMap>();
    return {};
}

void PBXProject::setTargetAttributes(
    const std::shared_ptr<PBXTarget> &target, const PBXObjectMap &attrs)
{
    auto map = d->targetAttributesMap();
    map[target->identifier().toString()] = attrs;
    d->setTargetAttributesMap(map);
}

PBXObjectValue PBXProject::targetAttribute(
    const std::shared_ptr<PBXTarget> &target, const std::string &attributeName) const
{
    const auto attrs = targetAttributes(target);
    auto it = attrs.find(attributeName);
    if (it != attrs.cend())
        return (*it).second;
    return {};
}

void PBXProject::setTargetAttribute(
    const std::shared_ptr<PBXTarget> &target,
    const std::string &attributeName,
    const PBXObjectValue &value)
{
    auto attrs = targetAttributes(target);
    attrs[attributeName] = value;
    setTargetAttributes(target, attrs);
}

void PBXProject::removeTargetAttribute(
    const std::shared_ptr<PBXTarget> &target, const std::string &attributeName)
{
    auto attrs = targetAttributes(target);
    auto it = attrs.find(attributeName);
    if (it != attrs.cend()) {
        attrs.erase(it);
        setTargetAttributes(target, attrs);
    }
}

std::string PBXProject::projectWrapperPath() const
{
    const auto pos = d->projectAbsolutePath.find_last_of('/');
    if (pos != std::string::npos)
        return d->projectAbsolutePath.substr(0, pos);
    return {};
}

std::string PBXProject::projectFilePath() const
{
    return d->projectAbsolutePath;
}

std::string PBXProject::projectDirPath() const
{
    return d->projectDirPath;
}

void PBXProject::setProjectDirPath(const std::string &projectDirPath)
{
    d->projectDirPath = projectDirPath;
}

std::string PBXProject::projectRoot() const
{
    return d->projectRoot;
}

void PBXProject::setProjectRoot(const std::string &projectRoot)
{
    d->projectRoot = projectRoot;
}

void PBXProject::setBuildSetting(const std::string &key, const PBXObjectValue &value)
{
    for (auto &configuration : d->configurationList->buildConfigurations())
        configuration->setBuildSetting(key, value);
}

void PBXProject::setBuildSetting(
    const std::string &key, const std::string &condition, const PBXObjectValue &value)
{
    for (auto &configuration : d->configurationList->buildConfigurations())
        configuration->setBuildSetting(key, condition, value);
}

std::shared_ptr<XCConfigurationList> PBXProject::buildConfigurationList() const
{
    return d->configurationList;
}
