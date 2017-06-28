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

#ifndef PBXTARGET_H
#define PBXTARGET_H

#include "pbxobject.h"
#include "pbxproducttype.h"

class PBXBuildPhase;
class PBXFileReference;
class PBXProject;
class PBXTargetDependency;
class XCConfigurationList;

class PBXTargetPrivate;

class PBXTarget : public PBXObject
{
public:
    explicit PBXTarget(const std::shared_ptr<PBXProject> &parent);

    PBXTarget(const PBXTarget &) = delete;
    PBXTarget &operator=(const PBXTarget &) = delete;

    ~PBXTarget() override;

    PBXObjectMap toMap() const override;

    std::string name() const;
    void setName(const std::string &name);

    std::string productName() const;
    void setProductName(const std::string &productName);

    PBX::PBXProductType productType() const;
    void setProductType(PBX::PBXProductType productType);

    /*!
     * File reference to the target's output file.
     */
    const std::weak_ptr<PBXFileReference> productReference() const;
    void setProductReference(const std::shared_ptr<PBXFileReference> &productReference);

    /*!
     * List of the target's build configurations. This is never NULL.
     */
    std::shared_ptr<XCConfigurationList> buildConfigurationList() const;

    std::vector<std::shared_ptr<PBXTargetDependency>> &targetDependencies();

    std::string expandedValue(const std::string &string, void *buildParameters) const;

    PBXObjectValue buildSetting(const std::string &key, const std::string &buildConfigurationName);
    void setBuildSetting(
        const std::string &key,
        const PBXObjectValue &value,
        const std::string &buildConfigurationName);
    void setBuildSetting(const std::string &key, const PBXObjectValue &value);

    std::vector<std::shared_ptr<PBXBuildPhase>> buildPhases() const;
    std::shared_ptr<PBXBuildPhase> buildPhaseOfClass(void *clazz) const;
    void addBuildPhase(const std::shared_ptr<PBXBuildPhase> &buildPhase);
    std::shared_ptr<PBXBuildPhase> defaultFrameworksBuildPhase() const;
    std::shared_ptr<PBXBuildPhase> defaultLinkBuildPhase() const;
    std::shared_ptr<PBXBuildPhase> defaultSourceCodeBuildPhase() const;
    std::shared_ptr<PBXBuildPhase> defaultResourceBuildPhase() const;
    std::shared_ptr<PBXBuildPhase> defaultHeaderBuildPhase() const;

    std::string comment() const override;

    std::vector<char> hashData() const override;

private:
    std::unique_ptr<PBXTargetPrivate> d;
};

#endif // PBXTARGET_H
