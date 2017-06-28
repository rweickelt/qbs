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

#include "pbxtargetdependency.h"
#include "pbxcontaineritemproxy.h"
#include "pbxproject.h"
#include "pbxtarget.h"

#include <tools/stlutils.h>

using namespace qbs::Internal;

class PBXTargetDependencyPrivate
{
public:
    std::shared_ptr<PBXContainerItemProxy> targetProxy;
};

PBXTargetDependency::PBXTargetDependency()
    : d(std::make_unique<PBXTargetDependencyPrivate>())
{}

void PBXTargetDependency::init(const std::shared_ptr<PBXProject> &parent)
{
    d->targetProxy = std::make_shared<PBXContainerItemProxy>();
    d->targetProxy->setContainerPortal(parent);
}

std::shared_ptr<PBXTargetDependency> PBXTargetDependency::create(
    const std::shared_ptr<PBXProject> &parent)
{
    struct make_shared_enabler : public PBXTargetDependency
    {};
    auto p = std::make_shared<make_shared_enabler>();
    p->init(parent);
    return p;
}

PBXTargetDependency::~PBXTargetDependency() = default;

std::string PBXTargetDependency::isa() const
{
    return "PBXTargetDependency";
}

PBXObjectMap PBXTargetDependency::toMap() const
{
    PBXObjectMap self = PBXObject::toMap();
    if (d->targetProxy) {
        self.insert({PBXObjectIdentifier{"targetProxy"}, d->targetProxy->identifier()});
        if (auto target = d->targetProxy->target().lock())
            self.insert({PBXObjectIdentifier{"target"}, target->identifier()});
    }
    return self;
}

std::string PBXTargetDependency::comment() const
{
    return PBXObject::comment();
}

std::vector<char> PBXTargetDependency::hashData() const
{
    auto data = PBXObject::hashData();
    if (d->targetProxy) {
        if (auto target = d->targetProxy->target().lock()) {
            data.push_back(':');
            const auto targetName = target->name();
            data << std::vector<char>(targetName.cbegin(), targetName.cend());
        }
    }
    return data;
}

std::weak_ptr<PBXTarget> PBXTargetDependency::target() const
{
    return d->targetProxy->target();
}

void PBXTargetDependency::setTarget(const std::weak_ptr<PBXTarget> &target)
{
    d->targetProxy->setTarget(target);
}

std::shared_ptr<PBXContainerItemProxy> PBXTargetDependency::targetProxy() const
{
    return d->targetProxy;
}

void PBXTargetDependency::setTargetProxy(const std::shared_ptr<PBXContainerItemProxy> &targetProxy)
{
    d->targetProxy = targetProxy;
}
