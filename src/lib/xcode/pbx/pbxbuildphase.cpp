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

#include "pbxbuildphase.h"
#include "pbxbuildfile.h"
#include "pbxfilereference.h"
#include "pbxtarget.h"

#include <tools/stlutils.h>

using namespace qbs::Internal;

class PBXBuildPhasePrivate
{
public:
    std::weak_ptr<const PBXTarget> parent;
    std::vector<std::shared_ptr<PBXBuildFile>> buildFiles;
    bool runOnInstallOnly = false;
    PBXBuildActionMask buildActionMask = PBXBuildActionMask::All;
};

PBXBuildPhase::PBXBuildPhase(const std::shared_ptr<const PBXTarget> &parent)
    : d(std::make_unique<PBXBuildPhasePrivate>())
{
    d->parent = parent;
}

PBXBuildPhase::~PBXBuildPhase() = default;

PBXBuildActionMask PBXBuildPhase::buildActionMask() const
{
    return d->buildActionMask;
}

PBXObjectMap PBXBuildPhase::toMap() const
{
    PBXObjectMap self = PBXObject::toMap();
    self.insert(
        {PBXObjectIdentifier{"buildActionMask"}, PBXObjectValue(int64_t(d->buildActionMask))});

    std::vector<PBXObjectValue> fileReferenceList;
    for (const auto &buildFile : buildFiles())
        fileReferenceList.emplace_back(buildFile->identifier());
    self.insert({PBXObjectIdentifier{"files"}, fileReferenceList});

    self.insert(
        {PBXObjectIdentifier{"runOnlyForDeploymentPostprocessing"},
         PBXObjectValue(uint64_t(d->runOnInstallOnly ? 1 : 0))});

    return self;
}

std::vector<char> PBXBuildPhase::hashData() const
{
    std::vector<char> data;
    if (auto target = d->parent.lock())
        data << target->hashData();
    return data; // TODO: Build phases for which a target may have multiple of, will not work
}

bool PBXBuildPhase::runOnInstallOnly() const
{
    return d->runOnInstallOnly;
}

void PBXBuildPhase::setRunOnInstallOnly(bool runOnInstallOnly)
{
    d->runOnInstallOnly = runOnInstallOnly;

    // By default, shell scripts in Xcode are created with PBXBuildActionMask::All,
    // and will only ever be set to Build | Install (12) if the user checks and unchecks the
    // "Run script only when installing" box at least once. We'll match that behavior by requiring
    // the setRunOnInstallOnly API to be called at least once to get a non-All value.
    d->buildActionMask = PBXBuildActionMask::Install;
    if (!runOnInstallOnly)
        d->buildActionMask = static_cast<PBXBuildActionMask>(
            d->buildActionMask | PBXBuildActionMask::Build);
}

std::vector<std::shared_ptr<PBXBuildFile>> PBXBuildPhase::buildFiles() const
{
    return d->buildFiles;
}

std::shared_ptr<PBXBuildFile> PBXBuildPhase::addReference(
    const std::shared_ptr<PBXFileReference> &reference)
{
    for (const auto &buildFile : d->buildFiles) {
        if (buildFile->fileReference().lock() == reference)
            return buildFile;
    }

    auto buildFile = std::make_shared<PBXBuildFile>(
        std::static_pointer_cast<PBXBuildPhase>(shared_from_this()));
    buildFile->setFileReference(reference);
    d->buildFiles.push_back(buildFile);
    return buildFile;
}
