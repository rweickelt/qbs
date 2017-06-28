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

#ifndef PBXBUILDPHASE_H
#define PBXBUILDPHASE_H

#include "pbxobject.h"

class PBXBuildFile;
class PBXFileReference;
class PBXTarget;

class PBXBuildPhasePrivate;

/*!
 * \brief The PBXBuildActionMask enum is a set of flags indicating which build actions a build
 * phase will be run under.
 *
 * For shell script build phases the build action can be either Install or Build+Install.
 * Other build phases are always set to the All value.
 */
enum PBXBuildActionMask {
    Build = 4,
    Install = 8,
    All = 0x7FFFFFFF,
};

class PBXBuildPhase : public PBXObject
{
public:
    PBXBuildPhase(const std::shared_ptr<const PBXTarget> &parent);
    ~PBXBuildPhase() override;

    virtual std::string name() const = 0;

    PBXBuildActionMask buildActionMask() const;

    PBXObjectMap toMap() const override;

    std::vector<char> hashData() const override;

    /*!
     * \brief Whether to run the build phase only during installation.
     * Corresponds to the "Run script only when installing" checkbox in Xcode.
     */
    bool runOnInstallOnly() const;
    void setRunOnInstallOnly(bool runOnInstallOnly);

    std::vector<std::shared_ptr<PBXBuildFile>> buildFiles() const;

    std::shared_ptr<PBXBuildFile> addReference(const std::shared_ptr<PBXFileReference> &reference);

private:
    std::unique_ptr<PBXBuildPhasePrivate> d;
};

#endif // PBXBUILDPHASE_H
