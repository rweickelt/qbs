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

#include "pbxbuildfile.h"
#include "pbxbuildphase.h"
#include "pbxfilereference.h"

#include <tools/stlutils.h>

#include <cassert>

using namespace qbs::Internal;

static const std::string kPBXBuildFileAttributes = "ATTRIBUTES";
static const std::string kPBXBuildFileLibraryWeakLinked = "Weak";

class PBXBuildFilePrivate
{
public:
    std::weak_ptr<PBXBuildPhase> parent;
    std::weak_ptr<PBXFileReference> reference;
    std::set<std::string> attributes;
};

PBXBuildFile::PBXBuildFile(const std::shared_ptr<PBXBuildPhase> &parent)
    : d(std::make_unique<PBXBuildFilePrivate>())
{
    d->parent = parent;
}

PBXBuildFile::~PBXBuildFile() = default;

std::string PBXBuildFile::isa() const
{
    return "PBXBuildFile";
}

PBXObjectMap PBXBuildFile::toMap() const
{
    PBXObjectMap self = PBXObject::toMap();
    if (auto ref = d->reference.lock())
        self.insert({PBXObjectIdentifier{"fileRef"}, ref->identifier()});

    PBXObjectMap settingsMap;
    if (!d->attributes.empty()) {
        const std::vector<std::string> v{d->attributes.cbegin(), d->attributes.cend()};
        settingsMap.insert({PBXObjectIdentifier{kPBXBuildFileAttributes}, PBXObjectValue(v)});
    }

    if (!settingsMap.empty())
        self.insert({PBXObjectIdentifier{"settings"}, settingsMap});

    return self;
}

std::weak_ptr<PBXFileReference> PBXBuildFile::fileReference() const
{
    return d->reference;
}

void PBXBuildFile::setFileReference(const std::weak_ptr<PBXFileReference> &reference)
{
    d->reference = reference;
}

std::set<std::string> PBXBuildFile::attributes() const
{
    return d->attributes;
}

bool PBXBuildFile::isWeakLinkedLibrary() const
{
    return contains(d->attributes, kPBXBuildFileLibraryWeakLinked);
}

void PBXBuildFile::setWeakLinkedLibrary(bool weakLinked)
{
    if (weakLinked) {
        d->attributes.insert(kPBXBuildFileLibraryWeakLinked);
    } else {
        auto it = d->attributes.find(kPBXBuildFileLibraryWeakLinked);
        if (it != d->attributes.cend())
            d->attributes.erase(it);
    }
}

std::string PBXBuildFile::comment() const
{
    if (auto ref = d->reference.lock()) {
        auto phase = d->parent.lock();
        assert(phase);
        return ref->name() + " in " + phase->name();
    }

    return PBXObject::comment();
}

std::vector<char> PBXBuildFile::hashData() const
{
    auto data = PBXObject::hashData();
    if (auto ref = d->reference.lock())
        data << ref->hashData();
    return data;
}
