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

#ifndef XCBUILDCONFIGURATION_H
#define XCBUILDCONFIGURATION_H

#include "pbxobject.h"

class PBXFileReference;
class XCConfigurationList;

class XCBuildConfigurationPrivate;

class XCBuildConfiguration : public PBXObject
{
public:
    explicit XCBuildConfiguration(const std::shared_ptr<XCConfigurationList> &list);
    ~XCBuildConfiguration() override;

    static std::string buildSettingKey(const std::string &key, const std::string &condition);

    std::string isa() const override;
    PBXObjectMap toMap() const override;

    std::string name() const;
    void setName(const std::string &name);

    std::shared_ptr<PBXFileReference> baseConfigurationReference() const;
    void setBaseConfigurationReference(const std::shared_ptr<PBXFileReference> &reference);

    PBXObjectValue buildSetting(const std::string &key) const;
    PBXObjectValue buildSetting(const std::string &key, const std::string &condition) const;
    void setBuildSetting(const std::string &key, const PBXObjectValue &value);
    void setBuildSetting(
        const std::string &key, const std::string &condition, const PBXObjectValue &value);

    std::string comment() const override;

    std::vector<char> hashData() const override;

private:
    std::unique_ptr<XCBuildConfigurationPrivate> d;
};

#endif // XCBUILDCONFIGURATION_H
