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

#include "xcodeschemesvisitor.h"
#include "io/xcschemewriter.h"
#include "pbx/pbxtarget.h"
#include "pbx/pbxtargetdependency.h"
#include "xcodegeneratorutils.h"
#include "xcscheme/xcscheme.h"
#include <api/runenvironment.h>
#include <logging/translator.h>

#include <QtCore/qprocess.h>

namespace qbs {

using namespace Internal;

void XcodeSchemesVisitor::visitProduct(
    const GeneratableProject &project,
    const GeneratableProjectData &,
    const GeneratableProductData &productData)
{
    auto qbsXcodeTarget = xcodeProject->targetNamed(productData.name().toStdString());
    if (!qbsXcodeTarget)
        throw qbs::ErrorInfo(
            Tr::tr("could not find PBXTarget for qbs product '%1'").arg(productData.name()));

    // Set up target dependencies
    for (const auto &dependencyName : productData.dependencies()) {
        // Multiplexed products depend on themselves; skip these
        if (productData.name() == dependencyName)
            continue;

        auto dependentXcodeTarget = xcodeProject->createTargetDependency();
        dependentXcodeTarget->setTarget(xcodeProject->targetNamed(dependencyName.toStdString()));
        if (dependentXcodeTarget->target().expired())
            throw qbs::ErrorInfo(
                Tr::tr("could not find PBXTarget for qbs product '%1'").arg(dependencyName));

        qbsXcodeTarget->targetDependencies().push_back(dependentXcodeTarget);
    }

    // Set up a scheme for the target
    QDir baseBuildDirectory = project.baseBuildDirectory();
    const auto xcodeWrapperName = project.name() + QStringLiteral(".xcodeproj");
    if (!baseBuildDirectory.cd(xcodeWrapperName))
        if (!baseBuildDirectory.mkdir(xcodeWrapperName) || !baseBuildDirectory.cd(xcodeWrapperName))
            throw ErrorInfo(Tr::tr("failed to make Xcode project wrapper directory"));

    static const auto xcshareddata = QStringLiteral("xcshareddata");
    static const auto xcschemes = QStringLiteral("xcschemes");
    QDir schemesDirectory(baseBuildDirectory);
    if (!schemesDirectory.cd(xcshareddata)) {
        if (!schemesDirectory.mkdir(xcshareddata) || !schemesDirectory.cd(xcshareddata)) {
            throw ErrorInfo(Tr::tr("failed to make Xcode project shared data directory"));
        }
    }
    if (!schemesDirectory.cd(xcschemes)) {
        if (!schemesDirectory.mkdir(xcschemes) || !schemesDirectory.cd(xcschemes)) {
            throw ErrorInfo(Tr::tr("failed to make Xcode project shared schemes directory"));
        }
    }

    const auto schemeFilePath(schemesDirectory.absoluteFilePath(
        QString::fromStdString(qbsXcodeTarget->name() + ".xcscheme")));
    XCScheme xcscheme;

    // This must be turned off because it conflicts with qbs build directory locking
    // and qbs itself handles the parallelism anyways
    xcscheme.setParallelizeBuildables(false);

    // Dependencies are handled entirely by qbs, so this is not necessary
    xcscheme.setBuildImplicitDependencies(false);

    xcscheme.setProject(xcodeProject);
    xcscheme.setTarget(qbsXcodeTarget);

    const std::vector<std::string> allProductDataKeys = [&project] {
        std::vector<std::string> out;
        project.forEach([&](const std::string &configurationName, const qbs::Project &) {
            out.push_back(configurationName);
        });
        return out;
    }();

    project.forEach([&](const std::string &configurationName, const qbs::Project &qbsProject) {
        // Xcode can't handle any per-configuration differences here,
        // so we have to pick a configuration to apply
        if (!XcodeGeneratorUtils::isXcodeDefaultConfiguration(
                configurationName, allProductDataKeys))
            return;

        auto configProductData = productData[configurationName];
        xcscheme.setRunnable(configProductData.isRunnable());

        if (!configProductData.isValid() || !configProductData.isEnabled())
            return;

        const auto env = qbsProject
                             .getRunEnvironment(
                                 configProductData,
                                 project.installOptions,
                                 QProcessEnvironment(),
                                 QStringList(),
                                 nullptr)
                             .runEnvironment();
        std::map<std::string, std::string> newEnv;
        for (const auto &key : env.keys())
            newEnv.insert({key.toStdString(), env.value(key).toStdString()});
        xcscheme.setRunEnvironment(newEnv);
    });

    XCSchemeWriter writer(schemeFilePath.toStdString());
    if (!writer.write(&xcscheme))
        throw ErrorInfo(Tr::tr("Failed to generate scheme %1").arg(schemeFilePath));
}

} // namespace qbs
