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

#include "pbxgroup.h"
#include "pbxfilereference.h"

#include <tools/stlutils.h>

using namespace qbs::Internal;

class PBXGroupPrivate
{
public:
    std::vector<std::shared_ptr<PBXReference>> children;
};

PBXGroup::PBXGroup(const std::shared_ptr<PBXGroup> &parent)
    : PBXReference(parent)
    , d(std::make_unique<PBXGroupPrivate>())
{}

PBXGroup::~PBXGroup() = default;

std::shared_ptr<PBXGroup> PBXGroup::groupWithName(
    const std::string &name, const std::shared_ptr<PBXGroup> &parentGroup)
{
    auto group = std::make_shared<PBXGroup>(parentGroup);
    group->setName(name);

    if (parentGroup)
        parentGroup->addItem(group);

    return group;
}

std::string PBXGroup::isa() const
{
    return "PBXGroup";
}

PBXObjectMap PBXGroup::toMap() const
{
    PBXObjectMap self = PBXReference::toMap();

    std::vector<PBXObjectValue> childIdentifiers;
    for (const auto &reference : d->children)
        childIdentifiers.emplace_back(reference->identifier());

    self.insert({PBXObjectIdentifier{"children"}, childIdentifiers});

    return self;
}

std::vector<std::shared_ptr<PBXReference>> PBXGroup::children() const
{
    return d->children;
}

bool PBXGroup::containsItem(const std::shared_ptr<PBXReference> &item) const
{
    return contains(d->children, item);
}

void PBXGroup::addItem(const std::shared_ptr<PBXReference> &item)
{
    d->children.push_back(item);
}

void PBXGroup::insertItem(const std::shared_ptr<PBXReference> &item, int index)
{
    d->children.insert(d->children.begin() + index, item);
}

void PBXGroup::removeItem(const std::shared_ptr<PBXReference> &item)
{
    auto it = std::find(d->children.cbegin(), d->children.cend(), item);
    if (it != d->children.cend())
        d->children.erase(it);
}

static std::string fileNameFromPath(const std::string &filePath)
{
    const auto last = filePath.find_last_of('/');
    return filePath.substr(last != std::string::npos ? last + 1 : 0);
}

std::vector<std::shared_ptr<PBXFileReference>> PBXGroup::addFiles(
    const std::vector<std::string> &files, PBX::PBXSourceTree sourceTree, bool skipExisting)
{
    std::vector<std::shared_ptr<PBXFileReference>> fileRefs;
    for (const auto &filePath : files) {
        auto fileReference = std::make_shared<PBXFileReference>(
            std::static_pointer_cast<PBXGroup>(shared_from_this()));
        fileReference->setPath(filePath);
        fileReference->setName(fileNameFromPath(filePath));
        fileReference->setSourceTree(sourceTree);
        if (skipExisting) {
            bool found = false;
            for (const auto &child : d->children) {
                const auto childRef = std::dynamic_pointer_cast<PBXFileReference>(child);
                if (childRef && *childRef == *fileReference) {
                    found = true;
                    break;
                }
            }

            if (found)
                continue;
        }

        d->children.push_back(fileReference);
        fileRefs.push_back(fileReference);
    }

    return fileRefs;
}

std::string PBXGroup::comment() const
{
    return !path().empty() ? path() : PBXReference::comment();
}

std::vector<char> PBXGroup::hashData() const
{
    auto data = PBXReference::hashData();
    auto parentGroup = std::dynamic_pointer_cast<PBXGroup>(this->parentGroup().lock());
    if (parentGroup) {
        data << parentGroup->hashData();
        data.push_back(':');
    }
    return data;
}
