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

#include "xcodesourcesbuildphase.h"
#include "pbx/pbxbuildphase.h"
#include "pbx/pbxbuildrule.h"
#include "pbx/pbxfilereference.h"
#include "pbx/pbxfiletype.h"
#include "pbx/pbxgroup.h"
#include "pbx/pbxnativetarget.h"
#include "pbx/pbxproject.h"
#include "pbx/pbxtarget.h"
#include "pbx/xcbuildconfiguration.h"
#include "pbx/xcconfigurationlist.h"
#include "xcodebuildsettingmapping.h"
#include "xcodegeneratorutils.h"

#include <QtCore/QMap>

namespace qbs {

class XcodeSourcesBuildPhasePrivate
{
public:
    std::shared_ptr<PBXProject> xcodeProject;
    std::shared_ptr<PBXTarget> xcodeTarget;
    bool isBuildableFileReference(const std::shared_ptr<PBXFileReference> &ref);
    std::vector<std::shared_ptr<PBXFileReference>> addGroupFiles(
        const std::shared_ptr<PBXGroup> &xcodeGroup, const GroupData &groupData);
};

XcodeSourcesBuildPhase::XcodeSourcesBuildPhase(
    const std::shared_ptr<PBXProject> &xcodeProject, const std::shared_ptr<PBXTarget> &xcodeTarget)
    : d(std::make_unique<XcodeSourcesBuildPhasePrivate>())
{
    d->xcodeProject = xcodeProject;
    d->xcodeTarget = xcodeTarget;
}

XcodeSourcesBuildPhase::~XcodeSourcesBuildPhase() = default;

void XcodeSourcesBuildPhase::addFiles(
    const GeneratableProject &project,
    const GeneratableProductData &productData,
    const std::shared_ptr<PBXGroup> &xcodeProductGroup)
{
    std::map<std::string, std::shared_ptr<PBXFileReference>> sourceFileNodes;
    std::map<std::string, std::vector<std::string>> sourceFileEnabledConfigurations;

    // Set up all the groups
    for (auto it = std::begin(productData.data), end = std::end(productData.data); it != end;
         ++it) {
        for (const auto &groupData : it.value().groups()) {
            // Ignore internal support groups
            if (groupData.name().startsWith(QStringLiteral("io.qt.qbs.internal."))
                || (groupData.name() == QStringLiteral("Provisioning Profiles")
                    && groupData.location().filePath().endsWith(QStringLiteral("xcode.qbs"))))
                continue;

            auto group = xcodeProductGroup;
            if (groupData.name() == productData.name()) {
                auto xcconfig = d->xcodeTarget->buildConfigurationList()->addBuildConfiguration(
                    XcodeGeneratorUtils::xcodeConfigurationName(it.key().toStdString()));

                // This group has the same name as the product itself so we'll just add the files
                // directly to the "product" group we created earlier instead of creating a new one
                for (const auto &setting : XcodeBuildSettingMapping::defaultBuildSettingsMap())
                    setting.applyToConfiguration(
                        xcconfig,
                        project,
                        project.projects.value(it.key()),
                        productData,
                        productData.data.value(it.key()),
                        groupData);

                d->xcodeTarget->setProductName(
                    d->xcodeTarget->buildSetting("PRODUCT_NAME", it.key().toStdString())
                        .get<std::string>());
            } else {
                // Create a group for this group
                group = PBXGroup::groupWithName(groupData.name().toStdString(), xcodeProductGroup);
            }

            // Add the source files to the group
            group->setSourceTree(PBX::PBXSourceTree::Group);

            // If the group is enabled, then we'll actually BUILD them in addition to merely listing them
            const auto fileRefs = d->addGroupFiles(group, groupData);
            for (const auto &ref : fileRefs) {
                sourceFileNodes[ref->path()] = ref;
                if (groupData.isEnabled()) {
                    if (d->isBuildableFileReference(ref))
                        d->xcodeTarget->defaultSourceCodeBuildPhase()->addReference(ref);
                    sourceFileEnabledConfigurations[ref->path()].push_back(it.key().toStdString());
                }
            }
        }
    }

    std::vector<std::string> excludedSources;
    for (const auto &sourceFileNode : sourceFileNodes) {
        for (auto projIt = project.projects.cbegin(); projIt != project.projects.cend(); ++projIt) {
            const auto enabledConfigs = sourceFileEnabledConfigurations[sourceFileNode.first];
            if (std::find(
                    enabledConfigs.cbegin(), enabledConfigs.cend(), projIt.key().toStdString())
                == enabledConfigs.cend())
                excludedSources.push_back(sourceFileNode.second->path());
        }
    }

    if (!excludedSources.empty()) {
        for (auto it = std::begin(productData.data), end = std::end(productData.data); it != end;
             ++it) {
            auto xcconfig = d->xcodeTarget->buildConfigurationList()->addBuildConfiguration(
                XcodeGeneratorUtils::xcodeConfigurationName(it.key().toStdString()));
            xcconfig->setBuildSetting(
                "EXCLUDED_SOURCE_FILE_NAMES", PBXObjectValue(excludedSources));
        }
    }
}

std::vector<std::shared_ptr<PBXFileReference>> XcodeSourcesBuildPhasePrivate::addGroupFiles(
    const std::shared_ptr<PBXGroup> &xcodeGroup, const GroupData &groupData)
{
    std::vector<std::string> relativeFilePaths;
    for (const auto &artifactData : groupData.allSourceArtifacts())
        relativeFilePaths.push_back(
            XcodeGeneratorUtils::makePathRelativeTo(
                artifactData.filePath().toStdString(), xcodeProject->projectDirPath()));

    // Add all the files in the group as file references so they show up in the project tree
    auto fileRefs = xcodeGroup->addFiles(relativeFilePaths);
    for (auto &ref : fileRefs) {
        if (!ref->path().empty() && ref->path().front() != '/')
            ref->setSourceTree(PBX::PBXSourceTree::Group);
    }

    return fileRefs;
}

bool XcodeSourcesBuildPhasePrivate::isBuildableFileReference(
    const std::shared_ptr<PBXFileReference> &ref)
{
    const auto fileType = PBXFileType::typeForFilePath(ref->path());

    // Header files might be buildable (for example if we're using Qt and have a moc rule)
    if (fileType == "sourcecode.c.h") {
        if (const auto nativeTarget = std::dynamic_pointer_cast<PBXNativeTarget>(xcodeTarget)) {
            for (const auto &rule : nativeTarget->buildRules()) {
                if (rule->filePatterns() == "*.h") {
                    return true;
                }
            }
        }
    }

    return PBXFileType::isBuildableFileType(fileType);
}

} // namespace qbs
