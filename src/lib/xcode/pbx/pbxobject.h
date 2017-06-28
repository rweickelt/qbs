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

#ifndef PBXOBJECT_H
#define PBXOBJECT_H

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class PBXObjectPrivate;

class PBXObjectIdentifier
{
public:
    PBXObjectIdentifier() = default;

    PBXObjectIdentifier(
        const std::string &identifier,
        const std::string &isa = std::string(),
        const std::string &comment = std::string())
    {
        _key = identifier;
        _isa = isa;
        _comment = comment;
    }

    bool empty() const { return _key.empty(); }

    std::string toString() const { return identifier(); }

    std::string identifier() const { return _key; }

    std::string isa() const { return _isa; }

    std::string comment() const { return _comment; }

    bool operator==(const PBXObjectIdentifier &other) const
    {
        return _key == other._key && _isa == other._isa && _comment == other._comment;
    }

    bool operator!=(const PBXObjectIdentifier &other) const { return !(*this == other); }

    bool operator<(const PBXObjectIdentifier &other) const
    {
        return _isa + _key < other._isa + other._key;
    }

private:
    std::string _key;
    std::string _isa;
    std::string _comment;
};

class PBXObjectValue;
using PBXObjectArray = std::vector<PBXObjectValue>;
using PBXObjectMap = std::map<PBXObjectIdentifier, PBXObjectValue>;
using PBXObjectData = std::vector<unsigned char>;

class PBXObjectValue
{
public:
    enum PBXObjectType { None, Array, Dictionary, String, Data, Identifier };

    PBXObjectValue()
        : _type(None)
    {}

    ~PBXObjectValue() = default;

    PBXObjectValue(const PBXObjectValue &other)
        : _type(None)
    {
        operator=(other);
    }

    PBXObjectValue &operator=(const PBXObjectValue &other)
    {
        if (this != &other) {
            switch ((_type = other._type)) {
            case Array:
                if (&array != &other.array)
                    array = other.array;
                break;
            case Dictionary:
                if (&dictionary != &other.dictionary)
                    dictionary = other.dictionary;
                break;
            case String:
                if (&string != &other.string)
                    string = other.string;
                break;
            case Data:
                if (&data != &other.data)
                    data = other.data;
                break;
            case Identifier:
                if (&identifier != &other.identifier)
                    identifier = other.identifier;
                break;
            case None:
                break;
            }
        }
        return *this;
    }

    PBXObjectValue(PBXObjectArray value)
        : _type(Array)
        , array(std::move(value))
    {}

    template<typename T>
    explicit PBXObjectValue(const std::vector<T> &value)
        : _type(Array)
        , array(PBXObjectArray())
    {
        for (const auto &val : value)
            array.push_back(PBXObjectValue(val));
    }

    PBXObjectValue(PBXObjectMap value)
        : _type(Dictionary)
        , dictionary(std::move(value))
    {}

    PBXObjectValue(const std::map<std::string, PBXObjectValue> &value)
        : _type(Dictionary)
        , dictionary(PBXObjectMap())
    {
        for (const auto &val : value)
            dictionary.insert({PBXObjectIdentifier(val.first), val.second});
    }

    PBXObjectValue(std::string value)
        : _type(String)
        , string(std::move(value))
    {}

    explicit PBXObjectValue(double value)
        : _type(String)
        , string(std::to_string(value))
    {
        if (string.find('.') != std::string::npos) {
            std::string::size_type n = string.size();
            for (; string[n - 1] == '0'; --n)
                ;
            string.resize(n);
        }
    }

    explicit PBXObjectValue(int64_t value)
        : _type(String)
        , string(std::to_string(value))
    {}

    explicit PBXObjectValue(uint64_t value)
        : _type(String)
        , string(std::to_string(value))
    {}

    PBXObjectValue(PBXObjectData value)
        : _type(Data)
        , data(std::move(value))
    {}

    PBXObjectValue(PBXObjectIdentifier value)
        : _type(Identifier)
        , identifier(std::move(value))
    {}

    static PBXObjectValue fromBool(bool value)
    {
        PBXObjectValue v;
        v._type = String;
        v.string = value ? "YES" : "NO";
        return v;
    }

    template<typename T>
    T get() const;

    PBXObjectType type() const { return _type; }

private:
    PBXObjectType _type;

    PBXObjectArray array;
    PBXObjectMap dictionary;
    std::string string;
    PBXObjectData data;
    PBXObjectIdentifier identifier;

    friend bool operator==(const PBXObjectValue &v1, const PBXObjectValue &v2);
};

class PBXObject : public std::enable_shared_from_this<PBXObject>
{
protected:
    explicit PBXObject();

public:
    PBXObject(const PBXObject &) = delete;
    PBXObject &operator=(const PBXObject &) = delete;

    virtual ~PBXObject();

    static std::string createIdentifier(const std::vector<char> &hashData);

    PBXObjectIdentifier identifier() const;
    void setIdentifier(const std::string &identifier);

    virtual std::string isa() const = 0;
    virtual PBXObjectMap toMap() const;
    virtual std::string comment() const;
    virtual std::vector<char> hashData() const;

private:
    std::unique_ptr<PBXObjectPrivate> d;
};

#endif // PBXOBJECT_H
