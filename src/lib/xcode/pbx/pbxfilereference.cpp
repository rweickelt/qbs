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

#include "pbxfilereference.h"
#include "pbxfileencoding.h"
#include "pbxfiletype.h"
#include "pbxgroup.h"
#include "pbxsourcetree.h"

#include <tools/stlutils.h>

using namespace qbs::Internal;

class PBXFileReferencePrivate
{
public:
};

PBXFileReference::PBXFileReference(const std::shared_ptr<PBXGroup> &parent)
    : PBXReference(parent)
    , d(std::make_unique<PBXFileReferencePrivate>())
{}

PBXFileReference::~PBXFileReference() = default;

std::string PBXFileReference::isa() const
{
    return "PBXFileReference";
}

PBXObjectMap PBXFileReference::toMap() const
{
    PBXObjectMap self = PBXReference::toMap();
    self.insert(
        {PBXObjectIdentifier{"fileEncoding"},
         PBXObjectValue(static_cast<uint64_t>(PBX::PBXFileEncoding::Default))});
    //    self.insert({ PBXObjectIdentifier { "explicitFileType" },
    //                  PBXFileType::typeForFilePath(path()) });
    //    self.insert({ PBXObjectIdentifier { "includeInIndex" }, 0ull });
    self.insert({PBXObjectIdentifier{"lastKnownFileType"}, PBXFileType::typeForFilePath(path())});
    return self;
}

std::vector<char> PBXFileReference::hashData() const
{
    auto data = PBXReference::hashData();
    if (auto parentGroup = this->parentGroup().lock()) {
        auto newData = parentGroup->hashData();
        newData.push_back(':');
        newData << data;
        return newData;
    }
    return data;
}
