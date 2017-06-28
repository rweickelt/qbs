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

#include "pbxobject.h"
#include <QtCore/qcryptographichash.h>
#include <QtCore/quuid.h>

#include <tools/stlutils.h>

#include <stdexcept>

using namespace qbs::Internal;

static std::map<std::string, std::vector<char>> generatedIdentifiers;

class PBXObjectPrivate
{
public:
    std::string identifier;
};

PBXObject::PBXObject()
    : d(std::make_unique<PBXObjectPrivate>())
{}

PBXObject::~PBXObject() = default;

std::string PBXObject::createIdentifier(const std::vector<char> &hashData)
{
    if (qEnvironmentVariableIsSet("QBS_XCODE_GENERATOR_DETERMINISTIC_IDENTIFIERS")) {
        QCryptographicHash hash(QCryptographicHash::Sha3_512);
        hash.addData(hashData.data(), static_cast<int>(hashData.size()));
        const auto result
            = QString::fromUtf8(hash.result().left(12).toHex().toUpper()).toStdString();
        if (containsKey(generatedIdentifiers, result)) {
            throw std::runtime_error(
                "Xcode project generator hash collision for identifier " + result
                + ".\nInput data: '" + hashData.data()
                + "'.\n"
                  "File a bug report and set the "
                  "QBS_XCODE_GENERATOR_NO_DETERMINISTIC_IDENTIFIERS\nenvironment variable to "
                  "work around.\n");
        }
        generatedIdentifiers.insert({result, hashData});
        return result;
    }

    return QString::fromLatin1(QUuid::createUuid().toByteArray().left(12).toHex().toUpper())
        .toStdString();
}

PBXObjectIdentifier PBXObject::identifier() const
{
    if (d->identifier.empty()) {
        const auto isa = this->isa();
        std::vector<char> id(isa.cbegin(), isa.cend());
        id.push_back(':');
        id << hashData();
        d->identifier = createIdentifier(id);
    }
    return {d->identifier, isa(), comment()};
}

void PBXObject::setIdentifier(const std::string &identifier)
{
    d->identifier = identifier;
}

PBXObjectMap PBXObject::toMap() const
{
    PBXObjectMap self;
    self.insert({PBXObjectIdentifier{"isa"}, isa()});
    return self;
}

std::string PBXObject::comment() const
{
    return isa();
}

std::vector<char> PBXObject::hashData() const
{
    return {};
}

template<>
PBXObjectValue PBXObjectValue::get<PBXObjectValue>() const
{
    return *this;
}

template<>
PBXObjectArray PBXObjectValue::get<PBXObjectArray>() const
{
    return _type == Array ? array : decltype(array)();
}

template<>
PBXObjectMap PBXObjectValue::get<PBXObjectMap>() const
{
    return _type == Dictionary ? dictionary : decltype(dictionary)();
}

template<>
std::string PBXObjectValue::get<std::string>() const
{
    return _type == String ? string : decltype(string)();
}

template<>
bool PBXObjectValue::get<bool>() const
{
    return _type == String ? string != "NO" : false;
}

template<>
PBXObjectData PBXObjectValue::get<PBXObjectData>() const
{
    return _type == Data ? data : decltype(data)();
}

template<>
PBXObjectIdentifier PBXObjectValue::get<PBXObjectIdentifier>() const
{
    return _type == Identifier ? identifier : decltype(identifier)();
}

template<>
std::vector<std::string> PBXObjectValue::get<std::vector<std::string>>() const
{
    std::vector<std::string> out;
    for (const auto &value : get<PBXObjectArray>())
        out.push_back(value.get<std::string>());
    return out;
}

bool operator==(const PBXObjectValue &v1, const PBXObjectValue &v2)
{
    if (v1._type != v2._type)
        return false;

    switch (v1._type) {
    case PBXObjectValue::None:
        return true;
    case PBXObjectValue::Array:
        return v1.array == v2.array;
    case PBXObjectValue::Dictionary:
        return v1.dictionary == v2.dictionary;
    case PBXObjectValue::String:
        return v1.string == v2.string;
    case PBXObjectValue::Data:
        return v1.data == v2.data;
    case PBXObjectValue::Identifier:
        return v1.identifier == v2.identifier;
    }
    Q_UNREACHABLE();
    return false;
}
