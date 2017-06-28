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

#include "pbxnativetarget.h"
#include "pbxbuildphase.h"
#include "pbxbuildrule.h"
#include "pbxfilereference.h"
#include "pbxproject.h"
#include "xcconfigurationlist.h"

#include <stdexcept>

class PBXNativeTargetPrivate
{
public:
    std::vector<std::shared_ptr<PBXBuildRule>> buildRules;
};

PBXNativeTarget::PBXNativeTarget(const std::shared_ptr<PBXProject> &parent)
    : PBXTarget(parent)
    , d(std::make_unique<PBXNativeTargetPrivate>())
{}

PBXNativeTarget::~PBXNativeTarget() = default;

std::string PBXNativeTarget::isa() const
{
    return "PBXNativeTarget";
}

PBXObjectMap PBXNativeTarget::toMap() const
{
    // This cannot be empty (and will crash Xcode if it is),
    // and is only used for native targets (not legacy targets),
    // though for the latter it will influence icons, which is nice.
    if (productType().empty())
        throw std::runtime_error("PBXTarget::productType cannot be empty");

    PBXObjectMap self = PBXTarget::toMap();
    self.insert(
        {PBXObjectIdentifier{"productInstallPath"}, PBXObjectValue("$(HOME)/Applications")});

    std::vector<PBXObjectValue> buildRuleReferences;
    buildRuleReferences.reserve(d->buildRules.size());
    for (const auto &buildRule : d->buildRules)
        buildRuleReferences.emplace_back(buildRule->identifier());
    self.insert({PBXObjectIdentifier{"buildRules"}, buildRuleReferences});

    return self;
}

std::vector<std::shared_ptr<PBXBuildRule>> PBXNativeTarget::buildRules() const
{
    return d->buildRules;
}

void PBXNativeTarget::addBuildRule(const std::shared_ptr<PBXBuildRule> &rule)
{
    d->buildRules.push_back(rule);
}
