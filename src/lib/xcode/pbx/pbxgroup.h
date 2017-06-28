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

#ifndef PBXGROUP_H
#define PBXGROUP_H

#include "pbxreference.h"

class PBXFileReference;

class PBXGroupPrivate;

class PBXGroup : public PBXReference
{
public:
    explicit PBXGroup(const std::shared_ptr<PBXGroup> &parent);
    ~PBXGroup() override;

    static std::shared_ptr<PBXGroup> groupWithName(
        const std::string &name, const std::shared_ptr<PBXGroup> &parentGroup);

    std::string isa() const override;
    PBXObjectMap toMap() const override;

    std::vector<std::shared_ptr<PBXReference>> children() const;

    bool containsItem(const std::shared_ptr<PBXReference> &item) const;

    void addItem(const std::shared_ptr<PBXReference> &item);
    void insertItem(const std::shared_ptr<PBXReference> &item, int index);
    void removeItem(const std::shared_ptr<PBXReference> &item);

    /*!
     * \param files list of absolute paths
     */
    std::vector<std::shared_ptr<PBXFileReference>> addFiles(
        const std::vector<std::string> &files,
        PBX::PBXSourceTree sourceTree = PBX::PBXSourceTree::Absolute,
        bool skipExisting = false);

    std::string comment() const override;

    std::vector<char> hashData() const override;

private:
    std::unique_ptr<PBXGroupPrivate> d;
};

#endif // PBXGROUP_H
