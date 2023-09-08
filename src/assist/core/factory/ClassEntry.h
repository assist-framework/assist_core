#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <set>
#include <memory>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/DataNode.h>

namespace assist::core {

class BaseObjectDescription {
public:
     std::string className;
     std::string templateName;
     std::string namespaceName;
//     std::map<std::string, std::string> attributes;

//     void setAttribute(const std::string name, const std::string val) {
//        attributes[name] = val;
//     }

//     std::string getAttribute(const std::string name) const {
//         std::map<std::string, std::string>::const_iterator it;
//        if((it = attributes.find(name)) != attributes.cend())
//            return it->second;
//         else
//            return std::string("");
//     }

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

    inline std::string getDefaultName() {
        static unsigned _ncreated = 0;
        _ncreated++;
        return _className + std::to_string(_ncreated);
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
        return BaseNode::SPtr(new core::DataNode<T>());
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
        return BaseNode::SPtr(new T());
    }
};

}
