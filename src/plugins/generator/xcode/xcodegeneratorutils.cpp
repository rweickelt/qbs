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

#include "xcodegeneratorutils.h"
#include "pbx/pbxobject.h"
#include <tools/qbsassert.h>
#include <tools/stlutils.h>

#include <cassert>
#include <locale>

namespace qbs {

std::string XcodeGeneratorUtils::makePathRelativeTo(
    const std::string &path, const std::string &basePath)
{
    auto rootPath = basePath;
    if (rootPath.empty() || rootPath.back() != '/')
        rootPath += '/';

    auto filePath = path;
    if (filePath.find(rootPath) == 0)
        filePath.erase(0, rootPath.size());

    return filePath;
}

bool XcodeGeneratorUtils::isXcodeDefaultConfiguration(
    const std::string &qbsConfigurationName, std::vector<std::string> allQbsConfigurations)
{
    static const auto xcodeDefaultConfigurationName = "Release";
    if (Internal::contains(allQbsConfigurations, xcodeDefaultConfigurationName))
        return xcodeConfigurationName(qbsConfigurationName) == xcodeDefaultConfigurationName;
    std::sort(allQbsConfigurations.begin(), allQbsConfigurations.end());
    return qbsConfigurationName == allQbsConfigurations.front();
}

std::string XcodeGeneratorUtils::xcodeConfigurationName(std::string variantName)
{
    QBS_CHECK(!variantName.empty());
    // TODO (abbapoh): The idea was to use "mac" names for configuratins, i.e. "Debug" instead of
    // "debug". However, this is not impelented correctly - the output project file still has both
    // "debug" and "Debug" names. Thus this won't work on case-sensetive FS (and also disallows to
    // compare paths for equality in bash scripts.
    // So, disable for now; need further investigation to do the correct fix.
    //    if (std::isalpha(variantName[0], std::locale()))
    //        variantName[0] = std::toupper(variantName[0], std::locale());
    return variantName;
}

// Order is significant due to productTypeIdentifier() search path
// See _productTypeIdentifiers in bundle.js
static const std::map<std::string, PBX::PBXProductType> productTypeIdentifiers()
{
    static std::map<std::string, PBX::PBXProductType> map{
        {"inapppurchase", PBX::XCInAppPurchaseContentProductType},
        {"applicationextension", PBX::XCApplicationExtensionProductType},
        {"xpcservice", PBX::XCXPCServiceProductType},
        {"application", PBX::PBXApplicationProductType},
        {"dynamiclibrary", PBX::PBXFrameworkProductType},
        {"loadablemodule", PBX::PBXBundleProductType},
        {"staticlibrary", PBX::XCStaticFrameworkProductType},
        {"kernelmodule", PBX::XCKernelExtensionProductType},
    };
    return map;
}

/*!
 * Returns the Xcode product type identifier corresponding to the Qbs product type name.
 */
PBX::PBXProductType XcodeGeneratorUtils::xcodeProductType(const GeneratableProductData &product)
{
    const auto productType = [&product] {
        std::vector<std::string> out;
        for (const auto &t : product.type())
            out.push_back(t.toStdString());
        return out;
    }();
    const auto isBundle = product.uniqueValue<bool>(
        [](const qbs::ProductData &data) {
            return data.moduleProperties()
                .getModuleProperty(QStringLiteral("bundle"), QStringLiteral("isBundle"))
                .toBool();
        },
        QStringLiteral(
            "bundle.isBundle must have the same values across all configurations "
            "of product '%1'")
            .arg(product.name()));
    if (isBundle) {
        for (const auto &it : productTypeIdentifiers()) {
            if (Internal::contains(productType, it.first))
                return it.second;
        }
    } else {
        if (Internal::contains(productType, "application"))
            return PBX::PBXToolProductType;
        if (Internal::contains(productType, "dynamiclibrary"))
            return PBX::PBXDynamicLibraryProductType;
        if (Internal::contains(productType, "staticlibrary"))
            return PBX::PBXStaticLibraryProductType;
    }

    return {};
}

/*!
 * \brief If the value is a path or list of paths,
 * returns it with the prefixes of paths replaced by $(SRCROOT), $(PROJECT_FILE_PATH)/.., etc.,
 * as appropriate.
 * If the value is not a path, returns the original value unmodified.
 */
PBXObjectValue XcodeGeneratorUtils::xcodeInsertPlaceholdersInValue(
    const GeneratableProject &project, const PBXObjectValue &variant)
{
    if (variant.type() == PBXObjectValue::Array) {
        PBXObjectArray list;
        for (const auto &v : variant.get<PBXObjectArray>())
            list.push_back(xcodeInsertPlaceholdersInValue(project, v));
        return list;
    }

    // If the value is a path and it begins with the value of SRCROOT or PROJECT_FILE_PATH/..,
    // replace it
    if (variant.type() == PBXObjectValue::String) {
        // This should end up being the same as PBXProject::projectDirPath(), but if projectDirPath
        // is the empty string (for example, when the xcodeproj resides in the qbs source directory,
        // things would break, so prefer the Qbs value (plus, it saves a parameter to this function)
        const QDir sourceDirectory = project.filePath().absolutePath();
        if (variant.get<std::string>().find(sourceDirectory.absolutePath().toStdString()) == 0)
            return variant.get<std::string>().replace(
                0, sourceDirectory.absolutePath().size(), "$(SRCROOT)");

        const QDir buildDirectory = project.baseBuildDirectory();
        Q_ASSERT(buildDirectory.isAbsolute() && buildDirectory.exists());
        if (variant.get<std::string>().find(buildDirectory.absolutePath().toStdString()) == 0)
            return variant.get<std::string>().replace(
                0, buildDirectory.absolutePath().size(), "$(QBS_BUILD_DIRECTORY)");

        if (variant.get<std::string>().find(QDir::homePath().toStdString()) == 0)
            return variant.get<std::string>().replace(0, QDir::homePath().size(), "$(HOME)");
    }

    return variant;
}

template<>
bool XcodeGeneratorUtils::getModuleProperty(
    const PropertyMap &map, const std::string &moduleName, const std::string &propertyName)
{
    return map
        .getModuleProperty(QString::fromStdString(moduleName), QString::fromStdString(propertyName))
        .toBool();
}

template<>
std::string XcodeGeneratorUtils::getModuleProperty(
    const PropertyMap &map, const std::string &moduleName, const std::string &propertyName)
{
    return map
        .getModuleProperty(QString::fromStdString(moduleName), QString::fromStdString(propertyName))
        .toString()
        .toStdString();
}

template<>
std::vector<std::string> XcodeGeneratorUtils::getModuleProperty(
    const PropertyMap &map, const std::string &moduleName, const std::string &propertyName)
{
    const auto list = map.getModuleProperty(
                             QString::fromStdString(moduleName),
                             QString::fromStdString(propertyName))
                          .toList();
    std::vector<std::string> out;
    for (const auto &v : list) {
        assert(v.canConvert<QString>());
        out.push_back(v.toString().toStdString());
    }
    return out;
}

template<>
PBXObjectValue XcodeGeneratorUtils::getModuleProperty(
    const PropertyMap &map, const std::string &moduleName, const std::string &propertyName)
{
    const auto type = map.getModuleProperty(
                             QString::fromStdString(moduleName),
                             QString::fromStdString(propertyName))
                          .typeId();
    switch (static_cast<QMetaType::Type>(type)) {
    case QMetaType::Bool:
        return PBXObjectValue::fromBool(getModuleProperty<bool>(map, moduleName, propertyName));
    case QMetaType::QString:
        return getModuleProperty<std::string>(map, moduleName, propertyName);
    case QMetaType::QStringList:
        return PBXObjectValue(
            getModuleProperty<std::vector<std::string>>(map, moduleName, propertyName));
    case QMetaType::UnknownType:
        return {};
    default:
        throw ErrorInfo(
            QStringLiteral("Cannot convert QVariant of type %d to PBXObjectValue").arg(type));
    }
}

} // namespace qbs
