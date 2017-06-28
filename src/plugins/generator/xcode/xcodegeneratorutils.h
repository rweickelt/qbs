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

#ifndef XCODEGENERATORUTILS_H
#define XCODEGENERATORUTILS_H

#include "pbx/pbxproducttype.h"
#include <generators/generatordata.h>

#include <string>

class PBXObjectValue;

namespace qbs {

class XcodeGeneratorUtils
{
public:
    XcodeGeneratorUtils() = delete;

    static std::string makePathRelativeTo(const std::string &path, const std::string &basePath);
    static bool isXcodeDefaultConfiguration(
        const std::string &qbsConfigurationName, std::vector<std::string> allQbsConfigurations);
    static std::string xcodeConfigurationName(std::string variantName);
    static PBXObjectValue xcodeInsertPlaceholdersInValue(
        const GeneratableProject &project, const PBXObjectValue &variant);
    static PBX::PBXProductType xcodeProductType(const GeneratableProductData &product);

    template<typename T>
    static T getModuleProperty(
        const PropertyMap &map, const std::string &moduleName, const std::string &propertyName);
};

template<>
bool XcodeGeneratorUtils::getModuleProperty(
    const PropertyMap &map, const std::string &moduleName, const std::string &propertyName);

template<>
std::string XcodeGeneratorUtils::getModuleProperty(
    const PropertyMap &map, const std::string &moduleName, const std::string &propertyName);

template<>
std::vector<std::string> XcodeGeneratorUtils::getModuleProperty(
    const PropertyMap &map, const std::string &moduleName, const std::string &propertyName);

template<>
PBXObjectValue XcodeGeneratorUtils::getModuleProperty(
    const PropertyMap &map, const std::string &moduleName, const std::string &propertyName);

} // namespace qbs

#endif // XCODEGENERATORUTILS_H
