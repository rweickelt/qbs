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

#include "pbxcontaineritemproxy.h"
#include "pbxproject.h"
#include "pbxtarget.h"
#include "pbxtargetdependency.h"

#include <tools/stlutils.h>

using namespace qbs::Internal;

class PBXContainerItemProxyPrivate
{
public:
    std::weak_ptr<PBXProject> containerPortal;
    std::weak_ptr<PBXTarget> target;
};

PBXContainerItemProxy::PBXContainerItemProxy()
    : d(std::make_unique<PBXContainerItemProxyPrivate>())
{}

PBXContainerItemProxy::~PBXContainerItemProxy() = default;

std::string PBXContainerItemProxy::isa() const
{
    return "PBXContainerItemProxy";
}

PBXObjectMap PBXContainerItemProxy::toMap() const
{
    PBXObjectMap self = PBXObject::toMap();
    if (auto containerPortal = d->containerPortal.lock())
        self.insert({PBXObjectIdentifier{"containerPortal"}, containerPortal->identifier()});

    // 1 == target reference
    self.insert({PBXObjectIdentifier{"proxyType"}, PBXObjectValue(uint64_t(1))});

    if (auto target = d->target.lock()) {
        // We deliberately don't store the actual PBXObjectIdentifier,
        // because Xcode itself doesn't write the ID with a comment annotation
        self.insert(
            {PBXObjectIdentifier{"remoteGlobalIDString"}, target->identifier().identifier()});
        self.insert({PBXObjectIdentifier{"remoteInfo"}, target->name()});
    }

    return self;
}

std::string PBXContainerItemProxy::comment() const
{
    return PBXObject::comment();
}

std::vector<char> PBXContainerItemProxy::hashData() const
{
    auto data = PBXObject::hashData();
    if (auto containerPortal = d->containerPortal.lock())
        data << containerPortal->hashData();

    if (auto target = d->target.lock())
        data << target->hashData();

    return data;
}

std::weak_ptr<PBXProject> PBXContainerItemProxy::containerPortal() const
{
    return d->containerPortal;
}

void PBXContainerItemProxy::setContainerPortal(const std::weak_ptr<PBXProject> &containerPortal)
{
    d->containerPortal = containerPortal;
}

std::weak_ptr<PBXTarget> PBXContainerItemProxy::target() const
{
    return d->target;
}

void PBXContainerItemProxy::setTarget(const std::weak_ptr<PBXTarget> &target)
{
    d->target = target;
}
