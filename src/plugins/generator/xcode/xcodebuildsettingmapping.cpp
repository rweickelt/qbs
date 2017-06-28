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

#include "xcodebuildsettingmapping.h"
#include "xcodegenerator.h"
#include "xcodegeneratorutils.h"

#include "pbx/pbx.h"
#include <qbs.h>

#include <QtCore/QMap>
#include <QtCore/qfile.h>
#include <QtCore/qjsondocument.h>
#include <QtCore/qjsonobject.h>
#include <QtCore/qprocess.h>
#include <QtCore/qversionnumber.h>

#include <map>

#include <logging/translator.h>
#include <tools/stlutils.h>
#include <tools/stringutils.h>

namespace qbs {

using namespace Internal;

static const std::string bundle = "bundle";
static const std::string cpp = "cpp";
static const std::string ib = "ib";
static const std::string xcode = "xcode";

static PBXObjectValue _xcodeTargetedDeviceFamily(
    const Project &project,
    const ProductData &product,
    const GroupData &group,
    const std::string &moduleName);

#define DECLARE_PBX_SETTINGS_FUNC(name) \
    static PBXObjectValue name( \
        const GeneratableProject &, \
        const Project &, \
        const GeneratableProductData &, \
        const ProductData &, \
        const GroupData &)
DECLARE_PBX_SETTINGS_FUNC(xcodeDebugInformationFormat);
DECLARE_PBX_SETTINGS_FUNC(xcodeExecutablePrefix);
DECLARE_PBX_SETTINGS_FUNC(xcodeExecutableSuffix);
DECLARE_PBX_SETTINGS_FUNC(xcodeInfoPlistFile);
DECLARE_PBX_SETTINGS_FUNC(xcodeInfoPlistOutputEncoding);
DECLARE_PBX_SETTINGS_FUNC(xcodeInstallPath);
DECLARE_PBX_SETTINGS_FUNC(xcodeArchitecture);
DECLARE_PBX_SETTINGS_FUNC(xcodeOnlyActiveArch);
DECLARE_PBX_SETTINGS_FUNC(xcodeBuildVariants);
DECLARE_PBX_SETTINGS_FUNC(xcodePreprocessorDefinitions);
DECLARE_PBX_SETTINGS_FUNC(xcodeResourcesTargetedDeviceFamily);
DECLARE_PBX_SETTINGS_FUNC(xcodeSdkRoot);
DECLARE_PBX_SETTINGS_FUNC(xcodeSkipInstall);
DECLARE_PBX_SETTINGS_FUNC(xcodeSupportedPlatforms);
DECLARE_PBX_SETTINGS_FUNC(xcodeTargetedDeviceFamily);
DECLARE_PBX_SETTINGS_FUNC(xcodeDylibVersion);
DECLARE_PBX_SETTINGS_FUNC(xcodeProductName);
DECLARE_PBX_SETTINGS_FUNC(xcodeUseHeadermap);
DECLARE_PBX_SETTINGS_FUNC(xcodeMacosDeploymentTarget);
DECLARE_PBX_SETTINGS_FUNC(xcodeIosDeploymentTarget);
DECLARE_PBX_SETTINGS_FUNC(xcodeTvosDeploymentTarget);
DECLARE_PBX_SETTINGS_FUNC(xcodeWatchosDeploymentTarget);
#undef DECLARE_PBX_SETTINGS_FUNC

static PBXObjectValue qbsProjectModuleProperty(
    const std::string &qbsModuleName,
    const std::string &qbsPropertyName,
    const qbs::Project &project)
{
    auto qbsModName = qbsModuleName;
    std::replace(qbsModName.begin(), qbsModName.end(), '.', '/');
    const auto modules = project.projectConfiguration();
    const auto module = modules.constFind(QString::fromStdString(qbsModName));
    if (module == modules.cend())
        return {};

    const auto properties = module.value().toMap();
    const auto property = properties.constFind(QString::fromStdString(qbsPropertyName));
    if (property == properties.cend())
        return {};

    const auto &val = property.value();
    switch (static_cast<QMetaType::Type>(val.typeId())) {
    case QMetaType::Bool:
        return PBXObjectValue::fromBool(val.toBool());
    case QMetaType::QByteArray: {
        const auto ba = val.toByteArray();
        return {std::vector<unsigned char>{ba.cbegin(), ba.cend()}};
    }
    case QMetaType::Double:
        return PBXObjectValue(val.toDouble());
    case QMetaType::Int:
        return PBXObjectValue(int64_t(val.toInt()));
    case QMetaType::QVariantList:
    case QMetaType::QStringList: {
        PBXObjectArray arr;
        for (const auto &str : val.toStringList())
            arr.emplace_back(str.toStdString());
        return {arr};
    }
    case QMetaType::LongLong:
        return PBXObjectValue(int64_t(val.toLongLong()));
    case QMetaType::QString:
        return {val.toString().toStdString()};
    case QMetaType::UInt:
        return PBXObjectValue(uint64_t(val.toUInt()));
    case QMetaType::ULongLong:
        return PBXObjectValue(uint64_t(val.toULongLong()));
    default:
        return {};
    }
}

template<typename T>
static T qbsModuleProperty(
    const std::string &qbsModuleName,
    const std::string &qbsPropertyName,
    const qbs::Project &project,
    const qbs::ProductData &product,
    const qbs::GroupData &group)
{
    if (product.isValid())
        return XcodeGeneratorUtils::getModuleProperty<T>(
            group.isValid() ? group.properties() : product.moduleProperties(),
            qbsModuleName,
            qbsPropertyName);
    return qbsProjectModuleProperty(qbsModuleName, qbsPropertyName, project).get<T>();
}

void XcodeBuildSettingMapping::applyToProject(
    PBXProject *xcodeProject, const GeneratableProject &p, const qbs::Project &project) const
{
    applyToConfiguration(xcodeProject->buildConfigurationList(), p, project);
}

void XcodeBuildSettingMapping::applyToTarget(
    PBXTarget *xcodeTarget,
    const GeneratableProject &p,
    const qbs::Project &project,
    const GeneratableProductData &product,
    const qbs::ProductData &productData,
    const qbs::GroupData &groupData) const
{
    applyToConfiguration(
        xcodeTarget->buildConfigurationList(), p, project, product, productData, groupData);
}

void XcodeBuildSettingMapping::applyToConfiguration(
    const std::shared_ptr<XCConfigurationList> &xcodeConfigurationList,
    const GeneratableProject &p,
    const Project &project,
    const GeneratableProductData &product,
    const ProductData &productData,
    const GroupData &groupData) const
{
    for (const auto &xcodeConfiguration : xcodeConfigurationList->buildConfigurations())
        applyToConfiguration(xcodeConfiguration, p, project, product, productData, groupData);
}

void XcodeBuildSettingMapping::applyToConfiguration(
    const std::shared_ptr<XCBuildConfiguration> &xcodeConfiguration,
    const GeneratableProject &p,
    const qbs::Project &project,
    const GeneratableProductData &product,
    const qbs::ProductData &productData,
    const qbs::GroupData &groupData) const
{
    PBXObjectValue xcodeValue;
    if (function) {
        xcodeValue = function(p, project, product, productData, groupData);
    } else if (isList) {
        PBXObjectArray list;

        for (const auto &qbsName : qbsNames) {
            const auto items = qbsModuleProperty<std::vector<std::string>>(
                qbsModule, qbsName, project, productData, groupData);
            for (const std::string &item : items)
                list.emplace_back(item);
        }

        if (!list.empty()) {
            list.emplace_back(std::string("$(inherited)"));
            xcodeValue = list;
        }
    } else {
        xcodeValue = qbsModuleProperty<PBXObjectValue>(
            qbsModule, qbsNames.front(), project, productData, groupData);
    }

    // TODO: Figure out what Xcode *really* does... I think it's this
    bool allowListSyntax = flags & XcodeBuildSettingFlags::AllowListSyntax;
    if (xcodeValue.type() == PBXObjectValue::Array) {
        const auto l = xcodeValue.get<PBXObjectArray>();
        if (l.size() <= 1)
            allowListSyntax = false; // || containsQuotedStrings ??? lineLength?
        if (l.empty() && flags & XcodeBuildSettingFlags::SkipEmptyValues)
            return;
    }

    if (!allowListSyntax && xcodeValue.type() == PBXObjectValue::Array)
        xcodeValue = join(xcodeValue.get<std::vector<std::string>>(), " ");

    if (xcodeValue.type() != PBXObjectValue::None) {
        xcodeValue = XcodeGeneratorUtils::xcodeInsertPlaceholdersInValue(p, xcodeValue);
        xcodeConfiguration->setBuildSetting(xcodeName, xcodeValue);
    }
}

static QVersionNumber sdkMinimumDeploymentTarget(const std::string &sdk)
{
    static std::map<std::string, QVersionNumber> cache;
    const auto cached = cache.find(sdk);
    if (cached != cache.end())
        return cached->second;

    QVersionNumber minimum;
    QProcess xcrun;
    xcrun.start(
        QStringLiteral("xcrun"),
        {QStringLiteral("--sdk"), QString::fromStdString(sdk), QStringLiteral("--show-sdk-path")});
    if (xcrun.waitForFinished(10000) && xcrun.exitCode() == 0) {
        const auto sdkPath = QString::fromUtf8(xcrun.readAllStandardOutput()).trimmed();
        QFile settings(sdkPath + QStringLiteral("/SDKSettings.json"));
        if (settings.open(QIODevice::ReadOnly)) {
            const auto targets = QJsonDocument::fromJson(settings.readAll())
                                     .object()
                                     .value(QStringLiteral("SupportedTargets"))
                                     .toObject();
            minimum = QVersionNumber::fromString(
                targets.value(QString::fromStdString(sdk))
                    .toObject()
                    .value(QStringLiteral("MinimumDeploymentTarget"))
                    .toString());
        }
    }
    cache.emplace(sdk, minimum);
    return minimum;
}

static PBXObjectValue clampedDeploymentTarget(
    const std::string &qbsProperty,
    const std::string &sdk,
    const Project &project,
    const ProductData &product,
    const GroupData &group)
{
    const auto value = qbsModuleProperty<std::string>(cpp, qbsProperty, project, product, group);
    if (value.empty())
        return {};

    const auto requested = QVersionNumber::fromString(QString::fromStdString(value));
    const auto minimum = sdkMinimumDeploymentTarget(sdk);
    if (!requested.isNull() && !minimum.isNull() && requested < minimum)
        return minimum.toString().toStdString();
    return value;
}

PBXObjectValue xcodeMacosDeploymentTarget(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    return clampedDeploymentTarget("minimumMacosVersion", "macosx", project, product, group);
}

PBXObjectValue xcodeIosDeploymentTarget(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    return clampedDeploymentTarget("minimumIosVersion", "iphoneos", project, product, group);
}

PBXObjectValue xcodeTvosDeploymentTarget(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    return clampedDeploymentTarget("minimumTvosVersion", "appletvos", project, product, group);
}

PBXObjectValue xcodeWatchosDeploymentTarget(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    return clampedDeploymentTarget("minimumWatchosVersion", "watchos", project, product, group);
}

/*!
 * \brief Mapping of Xcode build settings to qbs module and property names or functions.
 */
std::vector<XcodeBuildSettingMapping> XcodeBuildSettingMapping::defaultBuildSettingsMap()
{
    return {
        XcodeBuildSettingMapping(
            "APPLICATION_EXTENSION_API_ONLY", cpp, "requireAppExtensionSafeApi"),
        XcodeBuildSettingMapping(
            "ARCHS", &xcodeArchitecture, XcodeBuildSettingFlags::SkipEmptyValues),
        XcodeBuildSettingMapping("ASSETCATALOG_COMPILER_APPICON_NAME", ib, "appIconName"),
        XcodeBuildSettingMapping("ASSETCATALOG_COMPILER_LAUNCHIMAGE_NAME", ib, "launchImageName"),
        XcodeBuildSettingMapping("ASSETCATALOG_NOTICES", ib, "notices"),
        XcodeBuildSettingMapping("ASSETCATALOG_OTHER_FLAGS", ib, "flags"),
        XcodeBuildSettingMapping("ASSETCATALOG_WARNINGS", ib, "warnings"),
        XcodeBuildSettingMapping(
            "BUILD_VARIANTS", &xcodeBuildVariants, XcodeBuildSettingMapping::SkipEmptyValues),
        XcodeBuildSettingMapping("CLANG_CXX_LANGUAGE_STANDARD", cpp, "cxxLanguageVersion"),
        XcodeBuildSettingMapping("CLANG_CXX_LIBRARY", cpp, "cxxStandardLibrary"),
        XcodeBuildSettingMapping("CLANG_ENABLE_OBJC_ARC", cpp, "automaticReferenceCounting"),
        XcodeBuildSettingMapping("CODE_SIGN_IDENTITY", xcode, "signingIdentity"),
        XcodeBuildSettingMapping("CREATE_INFOPLIST_SECTION_IN_BINARY", cpp, "embedInfoPlist"),
        XcodeBuildSettingMapping(
            "DEBUG_INFORMATION_FORMAT", &xcodeDebugInformationFormat, XcodeBuildSettingFlags::None),
        XcodeBuildSettingMapping(
            "DYLIB_CURRENT_VERSION", &xcodeDylibVersion, XcodeBuildSettingFlags::None),
        XcodeBuildSettingMapping("DYLIB_INSTALL_NAME_BASE", cpp, "installNamePrefix"),
        XcodeBuildSettingMapping(
            "EXECUTABLE_EXTENSION", &xcodeExecutableSuffix, XcodeBuildSettingFlags::None),
        XcodeBuildSettingMapping(
            "EXECUTABLE_PREFIX", &xcodeExecutablePrefix, XcodeBuildSettingFlags::None),
        XcodeBuildSettingMapping("FRAMEWORK_VERSION", bundle, "frameworkVersion"),
        XcodeBuildSettingMapping(
            "FRAMEWORK_SEARCH_PATHS", cpp, std::vector<std::string>{"frameworkPaths"}),
        XcodeBuildSettingMapping("GENERATE_PKGINFO_FILE", bundle, "generatePackageInfo"),
        XcodeBuildSettingMapping("GCC_C_LANGUAGE_STANDARD", cpp, "cLanguageVersion"),
        XcodeBuildSettingMapping("GCC_ENABLE_CPP_EXCEPTIONS", cpp, "enableExceptions"),
        XcodeBuildSettingMapping("GCC_ENABLE_OBJC_EXCEPTIONS", cpp, "enableExceptions"),
        XcodeBuildSettingMapping("GCC_ENABLE_CPP_RTTI", cpp, "enableRtti"),
        XcodeBuildSettingMapping("GCC_GENERATE_DEBUGGING_SYMBOLS", cpp, "debugInformation"),
        XcodeBuildSettingMapping("GCC_PREFIX_HEADER", cpp, "precompiledHeader"),
        XcodeBuildSettingMapping(
            "GCC_PREPROCESSOR_DEFINITIONS",
            &xcodePreprocessorDefinitions,
            XcodeBuildSettingFlags::AllowListSyntax),
        XcodeBuildSettingMapping("GCC_TREAT_WARNINGS_AS_ERRORS", cpp, "treatWarningsAsErrors"),
        XcodeBuildSettingMapping(
            "HEADER_SEARCH_PATHS", cpp, std::vector<std::string>{"includePaths"}),
        XcodeBuildSettingMapping(
            "IBC_COMPILER_AUTO_ACTIVATE_CUSTOM_FONTS", ib, "autoActivateCustomFonts"),
        XcodeBuildSettingMapping("IBC_ERRORS", ib, "errors"),
        XcodeBuildSettingMapping("IBC_FLATTEN_NIBS", ib, "flatten"),
        XcodeBuildSettingMapping("IBC_NOTICES", ib, "notices"),
        XcodeBuildSettingMapping("IBC_OTHER_FLAGS", ib, std::vector<std::string>{"flags"}),
        XcodeBuildSettingMapping("IBC_WARNINGS", ib, "warnings"),
        XcodeBuildSettingMapping(
            "IBSC_COMPILER_AUTO_ACTIVATE_CUSTOM_FONTS", ib, "autoActivateCustomFonts"),
        XcodeBuildSettingMapping("IBSC_ERRORS", ib, "errors"),
        XcodeBuildSettingMapping("IBSC_FLATTEN_NIBS", ib, "flatten"),
        XcodeBuildSettingMapping("IBSC_NOTICES", ib, "notices"),
        XcodeBuildSettingMapping("IBSC_OTHER_FLAGS", ib, std::vector<std::string>{"flags"}),
        XcodeBuildSettingMapping("IBSC_WARNINGS", ib, "warnings"),
        XcodeBuildSettingMapping("INFOPLIST_EXPAND_BUILD_SETTINGS", cpp, "processInfoPlist"),
        XcodeBuildSettingMapping("INFOPLIST_FILE", &xcodeInfoPlistFile),
        XcodeBuildSettingMapping("INFOPLIST_OUTPUT_FORMAT", &xcodeInfoPlistOutputEncoding),
        XcodeBuildSettingMapping("INSTALL_PATH", &xcodeInstallPath),
        XcodeBuildSettingMapping("IPHONEOS_DEPLOYMENT_TARGET", &xcodeIosDeploymentTarget),
        XcodeBuildSettingMapping(
            "LD_RUNPATH_SEARCH_PATHS",
            cpp,
            std::vector<std::string>{"rpaths"},
            XcodeBuildSettingFlags::None),
        XcodeBuildSettingMapping(
            "LIBRARY_SEARCH_PATHS", cpp, std::vector<std::string>{"libraryPaths"}),
        XcodeBuildSettingMapping("MACOSX_DEPLOYMENT_TARGET", &xcodeMacosDeploymentTarget),
        XcodeBuildSettingMapping("ONLY_ACTIVE_ARCH", &xcodeOnlyActiveArch),
        XcodeBuildSettingMapping(
            "OTHER_CFLAGS", cpp, std::vector<std::string>{"cFlags", "objcFlags"}),
        XcodeBuildSettingMapping(
            "OTHER_CODE_SIGN_FLAGS", xcode, std::vector<std::string>{"codesignFlags"}),
        XcodeBuildSettingMapping(
            "OTHER_CPLUSPLUSFLAGS", cpp, std::vector<std::string>{"cxxFlags", "objcxxFlags"}),
        XcodeBuildSettingMapping("OTHER_LDFLAGS", cpp, std::vector<std::string>{"linkerFlags"}),
        XcodeBuildSettingMapping("PRODUCT_BUNDLE_IDENTIFIER", bundle, "identifier"),
        XcodeBuildSettingMapping("PRODUCT_NAME", &xcodeProductName),
        XcodeBuildSettingMapping("PROVISIONING_PROFILE", xcode, "provisioningProfile"),
        XcodeBuildSettingMapping(
            "RESOURCES_TARGETED_DEVICE_FAMILY", &xcodeResourcesTargetedDeviceFamily),
        XcodeBuildSettingMapping("SDKROOT", &xcodeSdkRoot),
        XcodeBuildSettingMapping("SKIP_INSTALL", &xcodeSkipInstall),
        XcodeBuildSettingMapping(
            "SUPPORTED_PLATFORMS",
            &xcodeSupportedPlatforms,
            XcodeBuildSettingFlags::SkipEmptyValues),
        XcodeBuildSettingMapping("TARGETED_DEVICE_FAMILY", &xcodeTargetedDeviceFamily),
        XcodeBuildSettingMapping("TVOS_DEPLOYMENT_TARGET", &xcodeTvosDeploymentTarget),
        XcodeBuildSettingMapping("USE_HEADERMAP", &xcodeUseHeadermap),
        XcodeBuildSettingMapping("WATCHOS_DEPLOYMENT_TARGET", &xcodeWatchosDeploymentTarget),
        XcodeBuildSettingMapping("WRAPPER_EXTENSION", bundle, "extension"),
    };
}

PBXObjectValue xcodeDebugInformationFormat(
    const GeneratableProject &,
    const qbs::Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    if (qbsModuleProperty<bool>(cpp, "debugInformation", project, product, group)) {
        if (qbsModuleProperty<bool>(cpp, "separateDebugInfo", project, product, group))
            return std::string("dwarf-with-dsym");
        else
            return std::string("dwarf");
    }
    return {};
}

std::string xcodeExecutableEdge(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &gproduct,
    const ProductData &product,
    const GroupData &group,
    const std::string &edgeName)
{
    const auto type = XcodeGeneratorUtils::xcodeProductType(gproduct);
    if (type == PBX::PBXDynamicLibraryProductType)
        return qbsModuleProperty<std::string>(
            cpp, "dynamicLibrary" + edgeName, project, product, group);
    if (type == PBX::PBXStaticLibraryProductType)
        return qbsModuleProperty<std::string>(
            cpp, "staticLibrary" + edgeName, project, product, group);
    if (type == PBX::PBXApplicationProductType || type == PBX::PBXBundleProductType
        || type == PBX::PBXFrameworkProductType || type == PBX::PBXShallowBundleProductType
        || type == PBX::PBXShallowFrameworkProductType || type == PBX::PBXStaticLibraryProductType
        || type == PBX::PBXToolProductType || type == PBX::XCKernelExtensionProductType
        || type == PBX::XCShallowKernelExtensionProductType
        || type == PBX::XCStaticFrameworkProductType
        || type == PBX::XCApplicationExtensionProductType || type == PBX::XCXPCServiceProductType)
        return qbsModuleProperty<std::string>(
            cpp, "executable" + edgeName, project, product, group);

    return {};
}

PBXObjectValue xcodeExecutablePrefix(
    const GeneratableProject &p,
    const Project &project,
    const GeneratableProductData &gproduct,
    const ProductData &product,
    const GroupData &group)
{
    return xcodeExecutableEdge(p, project, gproduct, product, group, "Prefix");
}

PBXObjectValue xcodeExecutableSuffix(
    const GeneratableProject &p,
    const Project &project,
    const GeneratableProductData &gproduct,
    const ProductData &product,
    const GroupData &group)
{
    auto suffix = xcodeExecutableEdge(p, project, gproduct, product, group, "Suffix");
    if (suffix.find('.') == 0)
        suffix = suffix.substr(1);
    return suffix;
}

PBXObjectValue xcodeInfoPlistFile(
    const GeneratableProject &project,
    const qbs::Project &,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &)
{
    for (const auto &group : product.groups()) {
        for (const auto &artifact : group.sourceArtifacts()) {
            if (artifact.fileTags().contains(QStringLiteral("infoplist")))
                return "$(SRCROOT)/"
                       + XcodeGeneratorUtils::makePathRelativeTo(
                           artifact.filePath().toStdString(),
                           project.filePath().absolutePath().toStdString());
        }
    }

    return {};
}

PBXObjectValue xcodeInfoPlistOutputEncoding(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    const auto format = qbsModuleProperty<std::string>(
        bundle, "infoPlistFormat", project, product, group);
    if (format == "xml1")
        return std::string("XML");
    else if (format == "binary1")
        return std::string("binary");

    // If we don't know what the format is, return the original string (which may be invalid)
    // "same-as-input" is valid
    return !format.empty() ? PBXObjectValue(format) : PBXObjectValue();
}

PBXObjectValue xcodeInstallPath(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    const auto installPrefix = qbsModuleProperty<std::string>(
        "qbs", "installPrefix", project, product, group);
    const auto installDir = qbsModuleProperty<std::string>(
        "qbs", "installDir", project, product, group);
    if (!installPrefix.empty() && !installDir.empty())
        return {installPrefix + "/" + installDir};
    if (!installDir.empty())
        return {installDir};
    if (!installPrefix.empty())
        return {installPrefix};
    return {};
}

PBXObjectValue xcodeArchitecture(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    PBXObjectArray arr;
    if (product.isValid() && product.isMultiplexed()) {
        const auto archs = qbsModuleProperty<std::vector<std::string>>(
            "qbs", "architectures", project, product, group);
        for (const auto &arch : archs) {
            arr.emplace_back(
                canonicalTargetArchitecture(
                    QString::fromStdString(arch),
                    QString::fromStdString(
                        qbsModuleProperty<std::string>(cpp, "endianness", project, product, group)),
                    QString::fromStdString(
                        qbsModuleProperty<std::string>(
                            cpp, "targetVendor", project, product, group)),
                    QString::fromStdString(
                        qbsModuleProperty<std::string>(
                            cpp, "targetSystem", project, product, group)),
                    QString::fromStdString(
                        qbsModuleProperty<std::string>(cpp, "targetAbi", project, product, group)))
                    .toStdString());
        }
    } else {
        const auto targetArch = qbsModuleProperty<std::string>(
            cpp, "targetArch", project, product, group);
        if (!targetArch.empty())
            arr.emplace_back(targetArch);
    }
    return arr;
}

PBXObjectValue xcodeBuildVariants(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    PBXObjectArray arr;
    if (product.isValid() && product.isMultiplexed()) {
        const auto variants = qbsModuleProperty<std::vector<std::string>>(
            "qbs", "buildVariants", project, product, group);

        // Order certain values first, and note that "release" gets substituted for "normal"
        if (contains(variants, "release"))
            arr.emplace_back("normal");
        if (contains(variants, "debug"))
            arr.emplace_back("debug");
        if (contains(variants, "profile"))
            arr.emplace_back("profile");

        for (const auto &variant : variants)
            if (variant != "release" && !contains(arr, PBXObjectValue(variant)))
                arr.emplace_back(variant);
    } else if (!qbsModuleProperty<std::string>("qbs", "buildVariant", project, product, group)
                    .empty()) {
        // One variant keeps the unsuffixed product name, which Xcode calls "normal".
        arr.emplace_back("normal");
    }
    return arr;
}

PBXObjectValue xcodePreprocessorDefinitions(
    const GeneratableProject &,
    const qbs::Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    std::vector<std::string> defs;
    const auto defines = qbsModuleProperty<std::vector<std::string>>(
        cpp, "defines", project, product, group);
    for (const auto &def : defines) {
        std::string s;

        // Preprocessor definitions need to be double escaped since Xcode ignores quoted strings
        for (const char &c : def) {
            switch (c) {
            case '"':
                s.push_back('\\');
                // fall-through
            default:
                s.push_back(c);
                break;
            }
        }

        defs.push_back(s);
    }
    return PBXObjectValue(defs);
}

PBXObjectValue xcodeSdkRoot(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    const auto sdkName = qbsModuleProperty<std::string>(xcode, "sdkName", project, product, group);
    if (!sdkName.empty())
        return sdkName;

    const auto sysroot = qbsModuleProperty<std::string>("qbs", "sysroot", project, product, group);
    if (!sysroot.empty())
        return sysroot;

    const auto targetOS = qbsModuleProperty<std::vector<std::string>>(
        "qbs", "targetOS", project, product, group);
    if (contains(targetOS, "macos"))
        return std::string("macosx");
    if (contains(targetOS, "ios"))
        return std::string("iphoneos");
    if (contains(targetOS, "tvos"))
        return std::string("appletvos");
    if (contains(targetOS, "watchos"))
        return std::string("watchos");

    return {};
}

PBXObjectValue xcodeSkipInstall(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    return PBXObjectValue::fromBool(
        !qbsModuleProperty<bool>("qbs", "install", project, product, group));
}

PBXObjectValue xcodeSupportedPlatforms(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    std::vector<std::string> supportedPlatforms;
    const auto targetOS = qbsModuleProperty<std::vector<std::string>>(
        "qbs", "targetOS", project, product, group);
    if (contains(targetOS, "macos")) {
        supportedPlatforms.emplace_back("macosx");
    } else if (contains(targetOS, "ios")) {
        if (contains(targetOS, "ios-simulator"))
            supportedPlatforms.emplace_back("iphonesimulator");
        supportedPlatforms.emplace_back("iphoneos");
    } else if (contains(targetOS, "tvos")) {
        if (contains(targetOS, "tvos-simulator"))
            supportedPlatforms.emplace_back("appletvsimulator");
        supportedPlatforms.emplace_back("appletvos");
    } else if (contains(targetOS, "watchos")) {
        if (contains(targetOS, "watchos-simulator"))
            supportedPlatforms.emplace_back("watchsimulator");
        supportedPlatforms.emplace_back("watchos");
    }
    return PBXObjectValue(supportedPlatforms);
}

static inline int targetDeviceFamilyIdentifierFromName(const std::string &name)
{
    if (name == "iphone")
        return 1;
    if (name == "ipad")
        return 2;
    if (name == "tv")
        return 3;
    if (name == "watch")
        return 4;
    if (name == "car")
        return 5;
    return 0;
}

PBXObjectValue _xcodeTargetedDeviceFamily(
    const Project &project,
    const ProductData &product,
    const GroupData &group,
    const std::string &moduleName)
{
    std::vector<std::string> targetedDeviceFamily;
    const auto targetDevices = qbsModuleProperty<std::vector<std::string>>(
        moduleName, "targetDevices", project, product, group);
    for (const auto &targetDevice : targetDevices) {
        auto devId = targetDeviceFamilyIdentifierFromName(targetDevice);
        if (devId != 0)
            targetedDeviceFamily.push_back(std::to_string(devId));
    }

    if (!targetedDeviceFamily.empty())
        return join(targetedDeviceFamily, ",");

    return {};
}

PBXObjectValue xcodeResourcesTargetedDeviceFamily(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    return _xcodeTargetedDeviceFamily(project, product, group, ib);
}

PBXObjectValue xcodeTargetedDeviceFamily(
    const GeneratableProject &,
    const Project &project,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &group)
{
    return _xcodeTargetedDeviceFamily(project, product, group, xcode);
}

PBXObjectValue xcodeDylibVersion(
    const GeneratableProject &,
    const Project &,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &)
{
    if (contains(product.type(), QStringLiteral("dynamiclibrary")))
        return product.version().toStdString();
    return std::string();
}

PBXObjectValue xcodeProductName(
    const GeneratableProject &,
    const Project &,
    const GeneratableProductData &,
    const ProductData &product,
    const GroupData &)
{
    if (!product.targetName().isEmpty())
        return product.targetName().toStdString();
    if (!product.name().isEmpty())
        return product.name().toStdString();
    return {};
}

PBXObjectValue xcodeOnlyActiveArch(
    const GeneratableProject &,
    const Project &,
    const GeneratableProductData &,
    const ProductData &,
    const GroupData &)
{
    // Build every architecture in ARCHS, matching the list written at generation.
    return PBXObjectValue::fromBool(false);
}

PBXObjectValue xcodeUseHeadermap(
    const GeneratableProject &,
    const Project &,
    const GeneratableProductData &,
    const ProductData &,
    const GroupData &)
{
    // We never want to use headermaps in qbs-generated projects
    return PBXObjectValue::fromBool(false);
}

} // namespace qbs
