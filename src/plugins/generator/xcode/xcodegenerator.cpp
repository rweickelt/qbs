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

#include "xcodegenerator.h"
#include "xcodebuildsettingmapping.h"
#include "xcodeframeworksbuildphase.h"
#include "xcodegeneratorutils.h"
#include "xcodeschemesvisitor.h"
#include "xcodesourcesbuildphase.h"

#include "io/pbxprojectwriter.h"
#include "io/xcconfigwriter.h"
#include "io/xcsettingswriter.h"
#include "pbx/pbx.h"
#include "xcconfig/xcconfig.h"
#include "xcscheme/xcscheme.h"
#include "xcsettings/xcsettings.h"
#include <api/runenvironment.h>
#include <generators/generatableprojectiterator.h>
#include <generators/igeneratableprojectvisitor.h>
#include <logging/logger.h>
#include <logging/translator.h>
#include <tools/filesaver.h>
#include <tools/qbsassert.h>
#include <tools/shellutils.h>
#include <qbs.h>

#include <fstream>

#ifndef _WIN32
#include <sys/stat.h>
#endif

static const std::string kQbsRunnerFileName = "qbs";

namespace qbs {

using namespace Internal;

class XcodeGeneratorPrivate : public IGeneratableProjectVisitor
{
public:
    XcodeGeneratorPrivate(XcodeGenerator *generator)
        : q(generator)
    {}

    void visitProject(const GeneratableProject &project) override;
    void visitProjectData(
        const GeneratableProject &project,
        const GeneratableProjectData &parentProjectData,
        const GeneratableProjectData &projectData) override;
    void visitProjectData(const ProjectData &projectData, const QString &configuration) override;
    void visitProduct(
        const GeneratableProject &project,
        const GeneratableProjectData &projectData,
        const GeneratableProductData &productData) override;

    void addTargetArtifacts(
        const GeneratableProject &project,
        const GeneratableProductData &product,
        const std::shared_ptr<PBXTarget> &xcodeTarget);

    XcodeGenerator *q;
    std::shared_ptr<PBXProject> xcodeProject;

    std::map<std::string, std::shared_ptr<PBXGroup>> projectGroups;
    std::map<std::string, bool> multiplexAggregates;
};

XcodeGenerator::XcodeGenerator()
    : d(std::make_unique<XcodeGeneratorPrivate>(this))
{}

XcodeGenerator::~XcodeGenerator() = default;

static void addQtRules(
    const GeneratableProductData &product,
    const std::shared_ptr<PBXNativeTarget> &xcodeNativeTarget)
{
    bool foundQt = false;
    for (auto it = std::begin(product.data), end = std::end(product.data); it != end; ++it) {
        const auto qtBinPath = it.value()
                                   .moduleProperties()
                                   .getModuleProperty(
                                       QStringLiteral("Qt.core"), QStringLiteral("binPath"))
                                   .toString()
                                   .toStdString();
        if (!qtBinPath.empty()) {
            xcodeNativeTarget->setBuildSetting(
                "QT_INSTALL_PREFIX",
                QFileInfo(QString::fromStdString(qtBinPath)).path().toStdString(),
                it.key().toStdString());
            xcodeNativeTarget->setBuildSetting("QT_HOST_BINS", qtBinPath, it.key().toStdString());
            foundQt = true;
        }
    }

    if (foundQt) {
        auto rule = std::make_shared<PBXBuildRule>(xcodeNativeTarget);
        rule->setName("moc");
        rule->setFilePatterns("*.h");
        const std::string outputFile = "${DERIVED_FILE_DIR}/moc_${INPUT_FILE_BASE}.cpp";
        rule->addOutputFile(outputFile);
        rule->setScript(
            "\"${QT_HOST_BINS}/moc\" -D Q_OS_DARWIN -I \"$SDKROOT/usr/include\" -nn -o \""
            + outputFile + "\" \"${INPUT_FILE_PATH}\"");
        xcodeNativeTarget->addBuildRule(rule);
    }
}

static inline ArtifactData runnableOrPrimaryTargetArtifactForProduct(
    const qbs::ProductData &qbsProductData)
{
    // Easy in this case...
    if (qbsProductData.targetArtifacts().size() == 1)
        return qbsProductData.targetArtifacts().first();

    static const QStringList types{
        QStringLiteral("application"),
        QStringLiteral("dynamiclibrary"),
        QStringLiteral("staticlibrary"),
        QStringLiteral("loadablemodule")};

    for (const auto &ta : qbsProductData.targetArtifacts()) {
        for (const auto &type : types) {
            if (qbsProductData.type().contains(type) && ta.fileTags().contains(type))
                return ta;
        }
    }

    return {};
}

static inline QString runnableOrPrimaryTargetArtifactFilePathForProduct(
    const qbs::ProductData &qbsProductData)
{
    const bool isBundle = qbsProductData.moduleProperties()
                              .getModuleProperty(
                                  QStringLiteral("bundle"), QStringLiteral("isBundle"))
                              .toBool();
    if (isBundle) {
        return qbsProductData.properties().value(QStringLiteral("destinationDirectory")).toString()
               + QStringLiteral("/")
               + qbsProductData.moduleProperties()
                     .getModuleProperty(QStringLiteral("bundle"), QStringLiteral("bundleName"))
                     .toString();
    }

    auto p = runnableOrPrimaryTargetArtifactForProduct(qbsProductData);
    if (p.isValid())
        return p.filePath();

    return {};
}

QString XcodeGenerator::generatorName() const
{
    return QStringLiteral("xcode");
}

void XcodeGenerator::generate()
{
    GeneratableProjectIterator it(project());
    it.accept(d.get());

    for (const auto &product : d->multiplexAggregates) {
        if (!product.second) {
            throw qbs::ErrorInfo(QStringLiteral(
                                     "Product '%1' is multiplexed but does not have an aggregate. "
                                     "This is not supported by the Xcode generator.")
                                     .arg(QString::fromStdString(product.first)));
        }
    }

    XcodeSchemesVisitor schemesVisitor(d->xcodeProject);
    it.accept(&schemesVisitor);

    const std::string pbxprojFilePath = d->xcodeProject->projectFilePath();
    const std::string xcodeprojWrapperName
        = QFileInfo(QString::fromStdString(d->xcodeProject->projectWrapperPath()))
              .fileName()
              .toStdString();

    Internal::FileSaver file(pbxprojFilePath);
    if (!file.open())
        throw ErrorInfo(
            Tr::tr("Cannot open %s for writing").arg(QString::fromStdString(pbxprojFilePath)));

    PBXProjectWriter writer(file.device());
    if (!(writer.write(d->xcodeProject.get()) && file.commit()))
        throw ErrorInfo(
            Tr::tr("Failed to generate %1").arg(QString::fromStdString(pbxprojFilePath)));

    logger().qbsInfo() << Tr::tr("Generated %1").arg(QString::fromStdString(xcodeprojWrapperName));
}

static QDir tryCd(QDir &dir, const QString &directoryName, const char *errorText)
{
    QDir newDir = dir;
    if (!newDir.cd(directoryName))
        if (!newDir.mkdir(directoryName) || !newDir.cd(directoryName))
            throw ErrorInfo(Tr::tr(errorText));
    return newDir;
}

void XcodeGeneratorPrivate::visitProject(const GeneratableProject &project)
{
    const QString xcodeWrapperName = project.name() + QStringLiteral(".xcodeproj");
    QDir baseBuildDirectory = project.baseBuildDirectory();
    if (!baseBuildDirectory.cd(xcodeWrapperName))
        if (!baseBuildDirectory.mkdir(xcodeWrapperName) || !baseBuildDirectory.cd(xcodeWrapperName))
            throw ErrorInfo(Tr::tr("failed to make Xcode project wrapper directory"));

    const QString xcodeWorkspaceWrapperName = QStringLiteral("project.xcworkspace");
    const QString sharedWorkspaceDataDirName = QStringLiteral("xcshareddata");
    const QString userWorkspaceDataDirName = QStringLiteral("xcuserdata");

    QDir sharedWorkspaceDataDir = tryCd(
        baseBuildDirectory,
        xcodeWorkspaceWrapperName,
        "failed to make Xcode workspace wrapper directory");
    sharedWorkspaceDataDir = tryCd(
        sharedWorkspaceDataDir,
        sharedWorkspaceDataDirName,
        "failed to make Xcode workspace shared data directory");

    QDir userDataDir = tryCd(
        baseBuildDirectory,
        xcodeWorkspaceWrapperName,
        "failed to make shared Xcode workspace wrapper directory");
    userDataDir = tryCd(
        userDataDir,
        userWorkspaceDataDirName,
        "failed to make Xcode user workspace wrapper directory");

    const auto sharedWorkspaceSettingsFilePath
        = sharedWorkspaceDataDir.absoluteFilePath(QStringLiteral("WorkspaceSettings.xcsettings"))
              .toStdString();
    XCSettings sharedWorkspaceSettings;
    sharedWorkspaceSettings.setAutocreateSchemes(false);

    XCSettingsWriter writer(sharedWorkspaceSettingsFilePath);
    if (!writer.write(&sharedWorkspaceSettings))
        throw ErrorInfo(
            Tr::tr("Failed to generate workspace settings %1")
                .arg(QString::fromStdString(sharedWorkspaceSettingsFilePath)));

    // Create a shell script to invoke the qbs binary
    const auto qbsRunnerFilePath = sharedWorkspaceDataDir
                                       .absoluteFilePath(QString::fromStdString(kQbsRunnerFileName))
                                       .toStdString();
    std::ofstream qbsRunner(qbsRunnerFilePath);
    if (qbsRunner.is_open()) {
        auto &ts = qbsRunner;
        ts << "#!/bin/bash\n"
           << "set -e\n"
           << "userscript=\"$PROJECT_FILE_PATH/project.xcworkspace/xcuserdata/$USER.xcuserdatad/"
              "qbs\"\n"
           << "[ -f \"$userscript\" ] && . \"$userscript\"\n"
           << "[ -x \"$QBS\" ] || (>&2 echo \"'$QBS' not found or is not executable\" && exit 1)\n"
           << "\"$QBS\" \"$@\"\n"
           << "if [ -n \"$FULL_PRODUCT_NAME\" ] && [ -e \"$QBS_TARGET_PATH\" ] && "
              "[ \"$QBS_TARGET_PATH\" != \"$TARGET_BUILD_DIR/$FULL_PRODUCT_NAME\" ]; then\n"
           << "  mkdir -p \"$TARGET_BUILD_DIR\"\n"
           << "  rm -rf \"$TARGET_BUILD_DIR/$FULL_PRODUCT_NAME\"\n"
           << "  cp -R \"$QBS_TARGET_PATH\" \"$TARGET_BUILD_DIR/$FULL_PRODUCT_NAME\"\n"
           << "fi\n";
    }

#ifndef _WIN32
    chmod(qbsRunnerFilePath.data(), 0755);
#endif

    xcodeProject = PBXProject::createWithPath(
        baseBuildDirectory.absoluteFilePath(QStringLiteral("project.pbxproj")).toStdString());
    xcodeProject->setName(project.name().toStdString());

    auto runnerRef = xcodeProject->rootGroup()
                         ->addFiles({XcodeGeneratorUtils::makePathRelativeTo(
                             qbsRunnerFilePath, project.filePath().path().toStdString())})
                         .front();
    runnerRef->setSourceTree(PBX::PBXSourceTree::Group);

    // Only potentially add absolute paths if the qbs source directory and build directory differ;
    // this makes the Xcode project file relocatable (and thus version trackable) if generated in-source
    const std::string qbsSourceDirectory = project.filePath().absolutePath().toStdString();
    const bool isInSourceBuild = baseBuildDirectory.absolutePath().toStdString()
                                 == qbsSourceDirectory;
    if (!isInSourceBuild) {
        // TODO: Make it relative anyways
        xcodeProject->setProjectDirPath(qbsSourceDirectory);
        xcodeProject->rootGroup()->setPath(xcodeProject->projectDirPath());
    }

    const auto sharedGlobalConfig
        = sharedWorkspaceDataDir.absoluteFilePath(QStringLiteral("qbs.xcconfig")).toStdString();

    {
        XCConfig xcconfig;

        // Path to the qbs executable (found in PATH)
        xcconfig.insert("QBS", q->qbsExecutableFilePath().fileName().toStdString());
        if (!isInSourceBuild)
            xcconfig.insert("SYMROOT", std::string("$(QBS_BUILD_DIRECTORY)"));

        // Include a user-specific configuration file which stores the FULL path to qbs,
        // if such file exists
        xcconfig.addInclude("../xcuserdata/qbs.xcconfig", true);

        FileSaver saveFile(sharedGlobalConfig);
        if (!saveFile.open())
            throw ErrorInfo(
                Tr::tr("Cannot open %s for writing")
                    .arg(QString::fromStdString(sharedGlobalConfig)));

        XCConfigWriter configWriter(saveFile.device());
        if (!(configWriter.write(&xcconfig) && saveFile.commit()))
            throw ErrorInfo(
                Tr::tr("Failed to write %s").arg(QString::fromStdString(sharedGlobalConfig)));
    }

    {
        XCConfig xcconfig;
        xcconfig.insert("QBS", q->qbsExecutableFilePath().filePath().toStdString());

        const auto settingsDir = q->qbsSettingsDir().toStdString();
        if (!settingsDir.empty())
            xcconfig.insert("QBS_SETTINGS_DIR", settingsDir);

        const auto installRoot = project.installOptions.installRoot().toStdString();
        if (!installRoot.empty())
            xcconfig.insert("DSTROOT", installRoot);

        const QString globalConfig = userDataDir.absoluteFilePath(QStringLiteral("qbs.xcconfig"));
        FileSaver saveFile(globalConfig.toStdString());
        if (!saveFile.open())
            throw ErrorInfo(Tr::tr("Cannot open %s for writing").arg(globalConfig));

        XCConfigWriter configWriter(saveFile.device());
        if (!(configWriter.write(&xcconfig) && saveFile.commit()))
            throw ErrorInfo(Tr::tr("Failed to write %s").arg(globalConfig));

        auto globalConfigRef = xcodeProject->rootGroup()
                                   ->addFiles({XcodeGeneratorUtils::makePathRelativeTo(
                                       sharedGlobalConfig,
                                       project.filePath().path().toStdString())})
                                   .front();
        globalConfigRef->setSourceTree(PBX::PBXSourceTree::Group);

        project.forEach([&](const QString &configurationName, const Project &) {
            auto buildConfig = xcodeProject->buildConfigurationList()->addBuildConfiguration(
                XcodeGeneratorUtils::xcodeConfigurationName(configurationName.toStdString()));
            buildConfig->setBaseConfigurationReference(globalConfigRef);
        });
    }
}

void XcodeGeneratorPrivate::visitProjectData(
    const GeneratableProject &project,
    const GeneratableProjectData &parentProjectData,
    const GeneratableProjectData &projectData)
{
    const auto parentGroup = [this, &parentProjectData]() {
        if (parentProjectData.isValid()) {
            if (auto g = projectGroups[parentProjectData.name().toStdString()])
                return g;
        }
        return xcodeProject->rootGroup();
    }();

    auto projectName = projectData.name().toStdString();
    auto baseGroup = projectGroups[projectName];
    if (!baseGroup) {
        baseGroup = PBXGroup::groupWithName(projectName, parentGroup);
        baseGroup->setSourceTree(PBX::PBXSourceTree::Group);
        projectGroups[projectName] = baseGroup;
    }

    // Add the qbs project file for this project
    for (const auto &ref : baseGroup->addFiles({XcodeGeneratorUtils::makePathRelativeTo(
             project.filePath().absoluteFilePath().toStdString(),
             xcodeProject->projectDirPath())})) {
        if (ref->path().find('/') != 0)
            ref->setSourceTree(PBX::PBXSourceTree::Group);
    }

    project.forEach([&project, this](const QString &configurationName, const Project &qproject) {
        auto xcconfig = xcodeProject->buildConfigurationList()->addBuildConfiguration(
            XcodeGeneratorUtils::xcodeConfigurationName(configurationName.toStdString()));
        xcconfig->setBuildSetting("QBS_CONFIGURATION_PARAMETERS", [&project, &configurationName] {
            std::vector<std::string> out;
            for (const auto &value : project.commandLines[configurationName].mid(1))
                out.push_back(value.toStdString());
            return PBXObjectValue(out);
        }());
        for (const XcodeBuildSettingMapping &setting :
             XcodeBuildSettingMapping::defaultBuildSettingsMap())
            setting.applyToProject(xcodeProject.get(), project, qproject);
    });

    projectData.forEach([&project, this](const QString &configurationName, const ProjectData &) {
        auto xcconfig = xcodeProject->buildConfigurationList()->addBuildConfiguration(
            XcodeGeneratorUtils::xcodeConfigurationName(configurationName.toStdString()));
        xcconfig->setBuildSetting(
            "QBS_PROJECT_FILE_NAME", project.filePath().fileName().toStdString());
    });
}

void XcodeGeneratorPrivate::visitProjectData(const ProjectData &, const QString &configuration)
{
    auto xcconfig = xcodeProject->buildConfigurationList()->addBuildConfiguration(
        XcodeGeneratorUtils::xcodeConfigurationName(configuration.toStdString()));
    xcodeProject->buildConfigurationList()->setDefaultBuildConfiguration(xcconfig->name());

    // or baseBuildDirectory + profileName + '-' + buildVariant
    xcconfig->setBuildSetting("__QBS_BASE_BUILD_DIRECTORY", std::string("$(PROJECT_FILE_PATH)/.."));
    xcconfig->setBuildSetting(
        "QBS_BUILD_DIRECTORY", std::string("$(__QBS_BASE_BUILD_DIRECTORY:standardizepath)"));
    // The qbs script writes the product outside the files it lists as inputs.
    xcconfig->setBuildSetting("ENABLE_USER_SCRIPT_SANDBOXING", std::string("NO"));
}

static std::shared_ptr<PBXTarget> xcodeTargetForProduct(
    const std::shared_ptr<PBXProject> &xcodeProject, const GeneratableProductData &product)
{
    if (auto target = xcodeProject->targetNamed(product.name().toStdString()))
        return target;

    // Native targets without a type won't build, so use a legacy target in this case
    if (XcodeGeneratorUtils::xcodeProductType(product).empty())
        return std::make_shared<PBXLegacyTarget>(xcodeProject);

    // We always want to use native targets even when using qbs rules because indexing,
    // syntax highlighting and autocomplete for C/C++/Objective-C source code only works with
    // native targets.
    return std::make_shared<PBXNativeTarget>(xcodeProject);
}

static CommandLine commandLineForProject(
    const std::shared_ptr<PBXProject> &xcodeProject,
    const GeneratableProject &project,
    const QString &qbsSettingsDir,
    bool parenthesize = true)
{
    const auto makeVariable = [parenthesize](const std::string &name, bool quote = true) {
        std::string s;
        if (parenthesize)
            s = "$(" + name + ")";
        else
            s = "$" + name;
        if (quote)
            s = "\"" + s + "\"";
        return s;
    };

    CommandLine commandLine;
    commandLine.setProgram(
        makeVariable("PROJECT_FILE_PATH") + "/project.xcworkspace/xcshareddata/"
            + kQbsRunnerFileName,
        true);
    commandLine.appendRawArgument(QString::fromStdString(makeVariable("ACTION")));

    if (!qbsSettingsDir.isEmpty()) {
        commandLine.appendArgument(QStringLiteral("--settings-dir"));
        commandLine.appendRawArgument(QStringLiteral("$QBS_SETTINGS_DIR"));
    }

    commandLine.appendArgument(QStringLiteral("-f"));

    // Can't use xcodeInsertPlaceholdersInValue because we want to do a little acrobatics to get quoting 100% right...
    const QDir sourceDirectory(QString::fromStdString(xcodeProject->projectDirPath()));
    auto resultingFilePath = project.filePath().absoluteFilePath().toStdString();
    if (resultingFilePath.find(sourceDirectory.absolutePath().toStdString()) == 0) {
        resultingFilePath.replace(0, sourceDirectory.absolutePath().size(), std::string());
        commandLine.appendRawArgument(
            makeVariable("SRCROOT") + shellQuote(resultingFilePath, HostOsInfo::HostOsMacos));
    } else {
        commandLine.appendPathArgument(QString::fromStdString(resultingFilePath));
    }

    commandLine.appendArgument(std::string("-d"));
    commandLine.appendRawArgument(makeVariable("QBS_BUILD_DIRECTORY"));
    commandLine.appendArgument(std::string("-p"));
    commandLine.appendRawArgument(
        makeVariable("TARGET_NAME")); // target and product name are opposites in qbs and Xcode
    commandLine.appendArgument(std::string("--wait-lock"));
    commandLine.appendRawArgument(std::string("config:") + makeVariable("CONFIGURATION"));
    commandLine.appendRawArgument(makeVariable("QBS_CONFIGURATION_PARAMETERS", false));
    return commandLine;
}

// copied from qmake pbuilder_pbx.cpp
static bool compareProvisioningTeams(const QVariantMap &a, const QVariantMap &b)
{
    int aFree = a.value(QLatin1String("isFreeProvisioningTeam")).toBool() ? 1 : 0;
    int bFree = b.value(QLatin1String("isFreeProvisioningTeam")).toBool() ? 1 : 0;
    return aFree < bFree;
}

// copied from qmake pbuilder_pbx.cpp
static QList<QVariantMap> provisioningTeams()
{
    const QSettings xcodeSettings(
        QDir::homePath() + QLatin1String("/Library/Preferences/com.apple.dt.Xcode.plist"),
        QSettings::NativeFormat);
    const QVariantMap teamMap = xcodeSettings.value(QLatin1String("IDEProvisioningTeams")).toMap();
    QList<QVariantMap> flatTeams;
    for (QVariantMap::const_iterator it = teamMap.begin(), end = teamMap.end(); it != end; ++it) {
        const QString &emailAddress = it.key();
        QVariantMap team = it.value().toMap();
        team[QLatin1String("emailAddress")] = emailAddress;
        flatTeams.append(team);
    }

    // Sort teams so that Free Provisioning teams come last
    std::sort(flatTeams.begin(), flatTeams.end(), compareProvisioningTeams);
    return flatTeams;
}

void XcodeGeneratorPrivate::visitProduct(
    const GeneratableProject &project,
    const GeneratableProjectData &projectData,
    const GeneratableProductData &productData)
{
    const auto productName = productData.name().toStdString();

    // This method may be called multiple times in the case of multiplexing
    if (productData.isMultiplexed()) {
        const QString multiplexConfigurationId = productData.multiplexConfigurationId();
        multiplexAggregates[productName] = multiplexAggregates[productName]
                                           || multiplexConfigurationId.isEmpty();

        // Skip non-aggregates; we'll operate only on the aggregate instance here
        if (!multiplexConfigurationId.isEmpty())
            return;
    }

    auto xcodeTarget = xcodeTargetForProduct(xcodeProject, productData);
    xcodeTarget->setName(productName);
    xcodeTarget->setProductType(XcodeGeneratorUtils::xcodeProductType(productData));

    xcodeProject->setTargetAttribute(xcodeTarget, "ProvisioningStyle", PBXObjectValue("Automatic"));
    xcodeProject->setBuildSetting("CODE_SIGN_STYLE", PBXObjectValue("Automatic"));
    xcodeProject->setBuildSetting(
        "CODE_SIGN_IDENTITY", "sdk=iphoneos*", PBXObjectValue("iPhone Developer"));
    static const auto teams = provisioningTeams();
    const auto defaultTeamId
        = qEnvironmentVariable("QBS_XCODE_GENERATOR_DEFAULT_TEAM_ID").toStdString();
    if (!defaultTeamId.empty()) {
        xcodeProject->setTargetAttribute(
            xcodeTarget, "DevelopmentTeam", PBXObjectValue(defaultTeamId));
    } else if (teams.size() == 1) {
        const auto teamID = teams.first().value(QLatin1String("teamID")).toString().toStdString();
        xcodeProject->setTargetAttribute(xcodeTarget, "DevelopmentTeam", PBXObjectValue(teamID));
    } else if (teams.size() > 1) {
        qWarning(
            "There are %lld Apple development teams configured on your machine; "
            "you will need to manually select a development team for each target "
            "which requires code signing or set the environment variable "
            "QBS_XCODE_GENERATOR_DEFAULT_TEAM_ID",
            static_cast<long long>(teams.size()));
    } else {
        qWarning(
            "There are no Apple development teams configured on your machine; "
            "you will need to sign into a development team in Xcode.");
    }

    const auto qbsBuildCommandLineScript = [&](bool parenthesize = true) {
        return commandLineForProject(xcodeProject, project, q->qbsSettingsDir(), parenthesize)
            .toCommandLine(HostOsInfo::HostOsMacos)
            .toStdString();
    };

    if (auto xcodeLegacyTarget = std::dynamic_pointer_cast<PBXLegacyTarget>(xcodeTarget)) {
        xcodeLegacyTarget->setBuildWorkingDirectory(
            XcodeGeneratorUtils::xcodeInsertPlaceholdersInValue(
                project, xcodeProject->projectDirPath())
                .get<std::string>());
        xcodeLegacyTarget->setBuildToolPath("/bin/bash");

        xcodeLegacyTarget->setBuildArgumentsString(qbsBuildCommandLineScript());
        xcodeLegacyTarget->setPassBuildSettingsInEnvironment(true);
    }

    if (auto xcodeNativeTarget = std::dynamic_pointer_cast<PBXNativeTarget>(xcodeTarget)) {
        if (XcodeGenerator::useNativeRules()) {
            addQtRules(productData, xcodeNativeTarget);
        } else {
            auto qbsBuildPhase = std::make_shared<PBXShellScriptBuildPhase>(xcodeTarget);
            qbsBuildPhase->setName("qbs build");
            qbsBuildPhase->setShellPath("/bin/bash");
            qbsBuildPhase->setShellScript(qbsBuildCommandLineScript(false));
            qbsBuildPhase->setAlwaysOutOfDate(true);
            const auto productType = XcodeGeneratorUtils::xcodeProductType(productData);
            const bool xcodeCreatesWrapper
                = productType == PBX::PBXApplicationProductType
                  || productType == PBX::PBXBundleProductType
                  || productType == PBX::PBXFrameworkProductType
                  || productType == PBX::PBXShallowBundleProductType
                  || productType == PBX::PBXShallowFrameworkProductType
                  || productType == PBX::XCApplicationExtensionProductType
                  || productType == PBX::XCInAppPurchaseContentProductType
                  || productType == PBX::XCKernelExtensionProductType
                  || productType == PBX::XCShallowKernelExtensionProductType
                  || productType == PBX::XCStaticFrameworkProductType
                  || productType == PBX::XCXPCServiceProductType;
            if (!xcodeCreatesWrapper)
                qbsBuildPhase->setOutputPaths({"$(TARGET_BUILD_DIR)/$(FULL_PRODUCT_NAME)"});
            xcodeTarget->addBuildPhase(qbsBuildPhase);

            // Override all of Xcode's built-in rules so qbs can perform the build on its own
            static const std::vector<std::string> fileTypes{
                "compiled.air",         "file.bplist",
                "file.storyboard",      "file.xib",
                "folder.assetcatalog",  "folder.iconset",
                "folder.imagecatalog",  "folder.skatlas",
                "folder.stickers",      "image.png",
                "image.tiff",           "sourcecode.asm",
                "sourcecode.c",         "sourcecode.dtrace",
                "sourcecode.lex",       "sourcecode.metal",
                "sourcecode.mig",       "sourcecode.nasm",
                "sourcecode.opencl",    "sourcecode.rez",
                "sourcecode.swift",     "sourcecode.yacc",
                "text.plist.strings",   "text.plist.stringsdict",
                "text.plist",           "text.xml.dae",
                "wrapper.nib",          "wrapper.scnassets",
                "wrapper.storyboardc",  "wrapper.xcdatamodel",
                "wrapper.xcdatamodeld", "wrapper.xcmappingmodel"};
            for (const auto &fileType : fileTypes) {
                auto rule = std::make_shared<PBXBuildRule>(xcodeNativeTarget);
                // XCode 10 requires at least one output file for a script. Ok, give him one.
                rule->addOutputFile("${DERIVED_FILE_DIR}/${INPUT_FILE_PATH:identifier}.fake");
                rule->setFileType(fileType);
                rule->setEditable(false);
                rule->setRunOncePerArchitecture(false);
                rule->setScript("#");
                xcodeNativeTarget->addBuildRule(rule);
            }
        }
    }

    // Create a root PBX group for the target's files and other groups
    const auto xcodeProductGroup = PBXGroup::groupWithName(
        productName, projectGroups[projectData.name().toStdString()]);

    // Add the qbs project file for this product
    for (const auto &ref : xcodeProductGroup->addFiles({XcodeGeneratorUtils::makePathRelativeTo(
             productData.location().filePath().toStdString(), xcodeProject->projectDirPath())})) {
        if (ref->path().find('/') != 0)
            ref->setSourceTree(PBX::PBXSourceTree::Group);
    }

    XcodeSourcesBuildPhase sourcesBuildPhase(xcodeProject, xcodeTarget);
    sourcesBuildPhase.addFiles(project, productData, xcodeProductGroup);

    XcodeFrameworksBuildPhase frameworksBuildPhase(xcodeProject, xcodeTarget);
    frameworksBuildPhase.addLinkables(productData);

    addTargetArtifacts(project, productData, xcodeTarget);

    xcodeProject->addTarget(xcodeTarget);
}

void XcodeGeneratorPrivate::addTargetArtifacts(
    const GeneratableProject &project,
    const GeneratableProductData &product,
    const std::shared_ptr<PBXTarget> &xcodeTarget)
{
    const std::vector<std::string> allProductDataKeys = [&product] {
        std::vector<std::string> out;
        product.forEach([&](const std::string &configurationName, const qbs::ProductData &) {
            out.push_back(configurationName);
        });
        return out;
    }();

    product.forEach([&](const std::string &configurationName, const qbs::ProductData &productData) {
        // Xcode can't handle any per-configuration differences here,
        // so we have to pick a configuration to apply
        if (!XcodeGeneratorUtils::isXcodeDefaultConfiguration(
                configurationName, allProductDataKeys))
            return;

        // Add a reference for the main target artifact in root "Products" group
        const auto artifactFilePath = runnableOrPrimaryTargetArtifactFilePathForProduct(
            productData);
        if (!artifactFilePath.isEmpty()) {
            auto realArtifactPath = XcodeGeneratorUtils::xcodeInsertPlaceholdersInValue(
                                        project, artifactFilePath.toStdString())
                                        .get<std::string>();
            if (!realArtifactPath.empty()) {
                const auto artifactFileName
                    = QFileInfo(QString::fromStdString(realArtifactPath)).fileName().toStdString();
                const auto refs = xcodeProject->productRefGroup()->addFiles(
                    {artifactFileName}, PBX::PBXSourceTree::BuildProductDir, true);
                for (const auto &ref : refs) {
                    // This causes Xcode to force the file reference to a relative path relative to the build products dir.
                    // The qbs runner copies the artifact there after the build.
                    // NOTE: This has been known to crash Xcode if set for a PBXLegacyTarget (claiming an empty string global hex ID)
                    xcodeTarget->setProductReference(ref);

                    // TODO: Technically this should be composed of other variables based on the product type
                    // $(WRAPPER_NAME) for bundles, $(EXECUTABLE_NAME) otherwise?
                    auto xcconfig = xcodeTarget->buildConfigurationList()->addBuildConfiguration(
                        XcodeGeneratorUtils::xcodeConfigurationName(configurationName));
                    xcconfig->setBuildSetting("FULL_PRODUCT_NAME", artifactFileName);
                    xcconfig->setBuildSetting("QBS_TARGET_PATH", realArtifactPath);
                }
            }
        }
    });
}

} // namespace qbs
