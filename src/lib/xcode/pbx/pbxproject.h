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

#ifndef PBXPROJECT_H
#define PBXPROJECT_H

#include "pbxcontainer.h"

class PBXTarget;
class PBXTargetDependency;
class XCConfigurationList;

class PBXProjectPrivate;

class PBXProject : public PBXContainer
{
    PBXProject();

public:
    PBXProject(const PBXProject &) = delete;
    PBXProject &operator=(const PBXProject &) = delete;

    ~PBXProject() override;

    struct Version
    {
        int major;
        int minor;
    };

    static std::shared_ptr<PBXProject> createWithPath(const std::string &projectAbsolutePath);
    std::shared_ptr<PBXTargetDependency> createTargetDependency();

    std::string isa() const override;
    PBXObjectMap toMap() const override;

    std::string comment() const override;

    std::vector<char> hashData() const override;

    std::shared_ptr<PBXGroup> frameworksRefGroup() const;

    /*!
     * Group in the root of the Xcode file tree which contains references to product target files.
     *
     * For example, this will contain references to output application and library executables.
     */
    std::shared_ptr<PBXGroup> productRefGroup() const;

    static bool isProjectWrapperExtension(const std::string &extension);

    std::vector<std::shared_ptr<PBXTarget>> targets() const;
    std::shared_ptr<PBXTarget> targetNamed(const std::string &targetName) const;

    void addTarget(const std::shared_ptr<PBXTarget> &target);

    std::string name() const;
    void setName(const std::string &name);

    std::map<std::string, PBXObjectValue> attributes() const;
    void setAttributes(const std::map<std::string, PBXObjectValue> &attributes);

    PBXObjectValue attribute(const std::string &name) const;
    void setAttribute(const std::string &name, const PBXObjectValue &value);
    void removeAttribute(const std::string &name);

    Version lastUpgradeCheck() const;
    void setLastUpgradeCheck(const Version &version);

    std::string classPrefix() const;
    void setClassPrefix(const std::string &classPrefix);

    std::string organizationName() const;
    void setOrganizationName(const std::string &organizationName);

    PBXObjectMap targetAttributes(const std::shared_ptr<PBXTarget> &target) const;
    void setTargetAttributes(const std::shared_ptr<PBXTarget> &target, const PBXObjectMap &attrs);

    PBXObjectValue targetAttribute(
        const std::shared_ptr<PBXTarget> &target, const std::string &attributeName) const;
    void setTargetAttribute(
        const std::shared_ptr<PBXTarget> &target,
        const std::string &attributeName,
        const PBXObjectValue &value);
    void removeTargetAttribute(
        const std::shared_ptr<PBXTarget> &target, const std::string &attributeName);

    /*!
     * Returns the path of the .xcodeproj wrapper directory.
     */
    std::string projectWrapperPath() const;

    /*!
     * Returns the path of the .pbxproj file.
     */
    std::string projectFilePath() const;

    std::string projectDirPath() const;
    void setProjectDirPath(const std::string &projectDirPath);

    std::string projectRoot() const;
    void setProjectRoot(const std::string &projectRoot);

    void setBuildSetting(const std::string &key, const PBXObjectValue &value);
    void setBuildSetting(
        const std::string &key, const std::string &condition, const PBXObjectValue &value);

    std::shared_ptr<XCConfigurationList> buildConfigurationList() const;

private:
    void init(const std::string &projectAbsolutePath);

    std::unique_ptr<PBXProjectPrivate> d;
};

#endif // PBXPROJECT_H
