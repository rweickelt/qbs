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

#include "xcodeframeworksbuildphase.h"
#include "pbx/pbxbuildfile.h"
#include "pbx/pbxbuildphase.h"
#include "pbx/pbxfilereference.h"
#include "pbx/pbxgroup.h"
#include "pbx/pbxproject.h"
#include "pbx/pbxtarget.h"
#include "xcodegeneratorutils.h"
#include <tools/qbsassert.h>
#include <tools/set.h>
#include <tools/stlutils.h>
#include <tools/stringutils.h>

namespace qbs {

using namespace Internal;

class XcodeFrameworksBuildPhasePrivate
{
public:
    std::shared_ptr<PBXProject> xcodeProject;
    std::shared_ptr<PBXTarget> xcodeTarget;
};

XcodeFrameworksBuildPhase::XcodeFrameworksBuildPhase(
    const std::shared_ptr<PBXProject> &xcodeProject, const std::shared_ptr<PBXTarget> &xcodeTarget)
    : d(std::make_unique<XcodeFrameworksBuildPhasePrivate>())
{
    d->xcodeProject = xcodeProject;
    d->xcodeTarget = xcodeTarget;
}

XcodeFrameworksBuildPhase::~XcodeFrameworksBuildPhase() = default;

void XcodeFrameworksBuildPhase::addLinkedLibrary(
    const std::string &sysroot, const std::string &absoluteLibraryPath, bool weak)
{
    // add 1 for the path separator
    const auto sysrootSize = !sysroot.empty() && absoluteLibraryPath.starts_with(sysroot + '/')
                                 ? sysroot.size() + 1
                                 : 0;
    const auto sysrootRelativeLibraryPath = absoluteLibraryPath.substr(sysrootSize);

    // Check for an existing reference (could happen if a library is specified multiple times)
    std::shared_ptr<PBXFileReference> existingReference;
    for (const auto &ref : d->xcodeProject->frameworksRefGroup()->children()) {
        if (const auto &fileRef = std::dynamic_pointer_cast<PBXFileReference>(ref)) {
            if ((fileRef->sourceTree() == PBX::PBXSourceTree::SdkRoot
                 && fileRef->path() == sysrootRelativeLibraryPath)
                || (fileRef->sourceTree() == PBX::PBXSourceTree::Absolute
                    && fileRef->path() == absoluteLibraryPath)) {
                existingReference = fileRef;
                break;
            }
        }
    }

    std::vector<std::shared_ptr<PBXFileReference>> refs;

    // Create a new file reference since one wasn't already found in the Frameworks group
    if (!existingReference) {
        refs = d->xcodeProject->frameworksRefGroup()->addFiles({absoluteLibraryPath});
        for (const auto &libraryRef : refs) {
            if (!sysroot.empty() && libraryRef->path().find(sysroot) == 0) {
                libraryRef->setPath(sysrootRelativeLibraryPath);
                libraryRef->setSourceTree(PBX::PBXSourceTree::SdkRoot);
            }
        }
    } else {
        refs.push_back(existingReference);
    }

    // Add the library to the Frameworks build phase
    for (const auto &libraryRef : refs) {
        if (const auto &libraryBuildRef
            = d->xcodeTarget->defaultFrameworksBuildPhase()->addReference(libraryRef))
            libraryBuildRef->setWeakLinkedLibrary(weak);
    }
}

void XcodeFrameworksBuildPhase::addBrokenLinkedLibrary(const std::string &libraryName, bool weak)
{
    for (const auto &libraryRef : d->xcodeProject->frameworksRefGroup()->addFiles({libraryName})) {
        QBS_CHECK(!libraryRef->path().empty());
        if (const auto &libraryBuildRef
            = d->xcodeTarget->defaultFrameworksBuildPhase()->addReference(libraryRef))
            libraryBuildRef->setWeakLinkedLibrary(weak);
    }
}

void XcodeFrameworksBuildPhase::addLinkables(
    const std::vector<std::string> &libraryNames,
    std::vector<std::string> &searchPaths,
    const std::string &sysroot,
    const std::string &prefix,
    const std::string &suffix,
    bool weak)
{
    for (const auto &libraryName : libraryNames) {
        // Whether a full path equivalent for the library was found
        bool foundFullPath = false;

        for (const auto &searchPath : searchPaths) {
            const auto candiateLibraryPath
                = QFileInfo(
                      QString::fromStdString(searchPath + "/" + prefix + libraryName + suffix))
                      .canonicalFilePath();
            if (QFileInfo(candiateLibraryPath).exists()) {
                addLinkedLibrary(sysroot, candiateLibraryPath.toStdString(), weak);
                foundFullPath = true;
                break;
            }
        }

        // Not a normal case, and will cause a build failure, but is better than silently ignoring it...
        if (!foundFullPath)
            addBrokenLinkedLibrary(prefix + libraryName + suffix, weak);
    }
}

void XcodeFrameworksBuildPhase::addLinkables(const GeneratableProductData &product)
{
    // Note: this essentially aggregates dependencies between all configurations.
    // For PBXLegacyTargets (our primary use case), it won't matter, but a smarter approach might
    // be to aggregate ONLY dependencies which are common to ALL configurations here,
    // and use raw linker flags for the differing ones.
    product.forEach([&](const QString &, const qbs::ProductData &productData) {
        auto sysroot = XcodeGeneratorUtils::getModuleProperty<std::string>(
            productData.moduleProperties(), "cpp", "sysroot");

        std::vector<std::string> frameworkPaths;
        frameworkPaths << XcodeGeneratorUtils::getModuleProperty<std::vector<std::string>>(
            productData.moduleProperties(), "cpp", "frameworkPaths");
        frameworkPaths << XcodeGeneratorUtils::getModuleProperty<std::vector<std::string>>(
            productData.moduleProperties(), "cpp", "systemFrameworkPaths");
        frameworkPaths << sysroot + "/Library/Frameworks";
        frameworkPaths << sysroot + "/System/Library/Frameworks";
        frameworkPaths << "/Library/Frameworks";
        frameworkPaths << "/System/Library/Frameworks";
        const auto frameworkNames
            = XcodeGeneratorUtils::getModuleProperty<std::vector<std::string>>(
                productData.moduleProperties(), "cpp", "frameworks");
        const auto weakFrameworkNames
            = XcodeGeneratorUtils::getModuleProperty<std::vector<std::string>>(
                productData.moduleProperties(), "cpp", "weakFrameworks");

        std::vector<std::string> libraryPaths;
        libraryPaths << XcodeGeneratorUtils::getModuleProperty<std::vector<std::string>>(
            productData.moduleProperties(), "cpp", "libraryPaths");
        libraryPaths << XcodeGeneratorUtils::getModuleProperty<std::vector<std::string>>(
            productData.moduleProperties(), "cpp", "systemLibraryPaths");
        libraryPaths << sysroot + "/usr/lib";
        libraryPaths << "/usr/lib";
        auto dynamicLibraries = XcodeGeneratorUtils::getModuleProperty<std::vector<std::string>>(
            productData.moduleProperties(), "cpp", "dynamicLibraries");
        auto staticLibraries = XcodeGeneratorUtils::getModuleProperty<std::vector<std::string>>(
            productData.moduleProperties(), "cpp", "staticLibraries");

        // A framework can't be strongly AND weakly linked...
        if (Set<std::string>(frameworkNames.cbegin(), frameworkNames.cend())
                .intersects(
                    Set<std::string>(weakFrameworkNames.cbegin(), weakFrameworkNames.cend())))
            throw ErrorInfo(QStringLiteral(
                "One or more frameworks appears in both cpp.frameworks and cpp.weakFrameworks"));

        auto allLibraries = std::vector<std::string>();
        allLibraries << dynamicLibraries << staticLibraries;
        for (const auto &library : allLibraries) {
            const QFileInfo fi(QString::fromStdString(library));
            if (fi.isAbsolute()) {
                std::string suffix;

                auto it1 = std::find(dynamicLibraries.cbegin(), dynamicLibraries.cend(), library);
                if (it1 != dynamicLibraries.cend()) {
                    dynamicLibraries.erase(it1);
                    suffix = ".dylib";
                }

                auto it2 = std::find(staticLibraries.cbegin(), staticLibraries.cend(), library);
                if (it2 != staticLibraries.cend()) {
                    staticLibraries.erase(it2);
                    suffix = ".a";
                }

                if (fi.exists())
                    addLinkedLibrary(sysroot, library);
                else
                    addBrokenLinkedLibrary("lib" + library + suffix);
            }
        }

        addLinkables(frameworkNames, frameworkPaths, sysroot, std::string(), ".framework");
        addLinkables(
            weakFrameworkNames, frameworkPaths, sysroot, std::string(), ".framework", true);
        addLinkables(dynamicLibraries, libraryPaths, sysroot, "lib", ".dylib");
        addLinkables(staticLibraries, libraryPaths, sysroot, "lib", ".a");
    });
}

} // namespace qbs
