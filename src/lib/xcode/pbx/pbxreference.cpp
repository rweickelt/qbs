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

#include "pbxreference.h"
#include "pbxgroup.h"

#include <tools/stlutils.h>
#include <tools/stringutils.h>

using namespace qbs::Internal;

class PBXReferencePrivate
{
public:
    std::weak_ptr<PBXGroup> parent;
    std::string name;
    std::string path;
    PBX::PBXSourceTree sourceTree = PBX::PBXSourceTree::Absolute;
    std::string sourceTreeVariable;
};

PBXReference::PBXReference(const std::shared_ptr<PBXGroup> &parent)
    : d(std::make_unique<PBXReferencePrivate>())
{
    d->parent = parent;
    setSourceTree(PBX::PBXSourceTree::Absolute);
}

PBXReference::~PBXReference() = default;

std::weak_ptr<PBXGroup> PBXReference::parentGroup() const
{
    return d->parent;
}

PBXObjectMap PBXReference::toMap() const
{
    PBXObjectMap self = PBXObject::toMap();

    if (!name().empty() && name() != path())
        self.insert({PBXObjectIdentifier{"name"}, name()});

    // Xcode crashes if path is empty, even though it should never be
    // This is a relative path including the file name
    if (!d->path.empty())
        self.insert({PBXObjectIdentifier{"path"}, d->path});

    self.insert({PBXObjectIdentifier{"sourceTree"}, sourceTreeVariable()});
    return self;
}

/*!
 * \brief PBXReference::name
 * \return display name of file or group, usually the same as the name of the file or directory.
 */
std::string PBXReference::name() const
{
    return d->name;
}

void PBXReference::setName(const std::string &name)
{
    d->name = name;
}

std::string PBXReference::path() const
{
    return d->path;
}

void PBXReference::setPath(const std::string &filePath)
{
    d->path = filePath;
}

PBX::PBXSourceTree PBXReference::sourceTree() const
{
    return d->sourceTree;
}

void PBXReference::setSourceTree(PBX::PBXSourceTree sourceTree)
{
    d->sourceTree = sourceTree;
    d->sourceTreeVariable = PBX::sourceTreeString(sourceTree);
}

std::string PBXReference::sourceTreeVariable() const
{
    return d->sourceTreeVariable;
}

void PBXReference::setSourceTree(const std::string &variableName)
{
    d->sourceTree = PBX::sourceTreeIdentifier(variableName);
    d->sourceTreeVariable = variableName;
}

std::string PBXReference::comment() const
{
    return name();
}

std::vector<char> PBXReference::hashData() const
{
    auto data = PBXObject::hashData();
    if (!d->path.empty()) {
        std::vector<std::string> pathComponents;
        std::shared_ptr<const PBXReference> ref = std::static_pointer_cast<const PBXReference>(
            shared_from_this());
        do {
            pathComponents.insert(std::begin(pathComponents), ref->path());
        } while ((ref = ref->parentGroup().lock()));

        const auto joined = qbs::Internal::join(pathComponents, "/");
        data << std::vector<char>(joined.cbegin(), joined.cend());
    } else if (!d->name.empty()) {
        data << std::vector<char>(d->name.cbegin(), d->name.cend());
    }
    return data;
}

bool operator==(const PBXReference &ref1, const PBXReference &ref2)
{
    return ref1.name() == ref2.name() && ref1.path() == ref2.path()
           && ref1.sourceTree() == ref2.sourceTree()
           && ref1.sourceTreeVariable() == ref2.sourceTreeVariable() && ref1.isa() == ref2.isa();
}
