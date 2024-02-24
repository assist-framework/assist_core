#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <set>
#include <memory>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/model/DataSignalNode.h>

namespace assist::core {

class BaseObjectDescription {
public:
     std::string className;
     std::string templateName;
     std::string namespaceName;
};

class BaseNode;

class ClassEntry {
    friend class ObjectFactory;
public:
    typedef std::shared_ptr<ClassEntry> SPtr;

    ClassEntry(const std::string & c,const std::string & n,const std::string & t)
    : _className(c)
    , _namespaceName(n)
    , _templateName(t) {}

    const std::string _className;
    const std::string _namespaceName;
    const std::string _templateName;

    static inline std::string getDefaultName(const std::string & cn) {
        static unsigned _ncreated = 0;
        _ncreated++;
        return cn + std::to_string(_ncreated);
    }

    inline std::string getDefaultName() {
        return getDefaultName(_className);
    }

private:
    virtual BaseNode::SPtr create() = 0;
};

template<class T>
class DataClassEntry : public ClassEntry {
public:

    DataClassEntry()
    : ClassEntry(core::helper::NameDecoder::decodeClassName(typeid(T)),
                 core::helper::NameDecoder::decodeNamespaceName(typeid(T)),
                 core::helper::NameDecoder::decodeTemplateName(typeid(T))) {}

    BaseNode::SPtr create() override {
        BaseNode::SPtr res(new core::DataNode<T>());
        res->setName(getDefaultName());
        return res;
    }
};

template<class T>
class DataSignalClassEntry : public ClassEntry {
public:

    DataSignalClassEntry()
    : ClassEntry(core::helper::NameDecoder::decodeClassName(typeid(T)),
                 core::helper::NameDecoder::decodeNamespaceName(typeid(T)),
                 core::helper::NameDecoder::decodeTemplateName(typeid(T))) {}

    BaseNode::SPtr create() override {
        BaseNode::SPtr res(new core::DataSignalNode<T>());
        res->setName(getDefaultName());
        return res;
    }
};

template<class T>
class TaskClassEntry : public ClassEntry {
public:

    TaskClassEntry()
    : ClassEntry(core::helper::NameDecoder::decodeClassName(typeid(T)),
                 core::helper::NameDecoder::decodeNamespaceName(typeid(T)),
                 core::helper::NameDecoder::decodeTemplateName(typeid(T))) {}

    BaseNode::SPtr create() override {
        BaseNode::SPtr res(new T());
        res->setName(getDefaultName());
        return res;
    }
};

}
