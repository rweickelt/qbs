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

#ifndef XCCONFIGURATIONLIST_H
#define XCCONFIGURATIONLIST_H

#include "pbxobject.h"

class PBXProject;
class PBXTarget;
class XCBuildConfiguration;

class XCConfigurationListPrivate;

class XCConfigurationList : public PBXObject
{
public:
    explicit XCConfigurationList(const std::shared_ptr<const PBXProject> &parent);
    explicit XCConfigurationList(const std::shared_ptr<const PBXTarget> &parent);
    ~XCConfigurationList() override;

    std::string isa() const override;
    PBXObjectMap toMap() const override;

    std::vector<std::shared_ptr<XCBuildConfiguration>> buildConfigurations() const;

    /*!
     * Adds a build configuration named \p name if one with that name does not already exist.
     * Returns the new or existing build configuration.
     */
    std::shared_ptr<XCBuildConfiguration> addBuildConfiguration(const std::string &name);
    void removeBuildConfiguration(const std::string &name);
    void setDefaultBuildConfiguration(const std::string &name);

    std::string comment() const override;

    std::vector<char> hashData() const override;

private:
    friend class XCBuildConfiguration;
    std::unique_ptr<XCConfigurationListPrivate> d;
};

#endif // XCCONFIGURATIONLIST_H
