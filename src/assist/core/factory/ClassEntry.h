#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <set>
#include <memory>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/GroupNode.h>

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

    ClassEntry(const std::string & c,const std::string & n,const std::string & t, const char * d)
    : _className(c)
    , _namespaceName(n)
    , _templateName(t)
    , m_description(d) {}

    const std::string _className;
    const std::string _namespaceName;
    const std::string _templateName;

    virtual const std::type_info & getType() = 0;

    const char *  getDescription() { return m_description; }

private:
    virtual BaseNode::SPtr create() = 0;
    const char * m_description;
};

template<class T>
class DataClassEntry : public ClassEntry {
public:

    DataClassEntry(const char * d)
    : ClassEntry(core::helper::NameDecoder::decodeClassName(typeid(T)),
                 core::helper::NameDecoder::decodeNamespaceName(typeid(T)),
                 core::helper::NameDecoder::decodeTemplateName(typeid(T)),
                 d)
    {}

    BaseNode::SPtr create() override {
        BaseNode::SPtr res(new core::DataNode<T>());
        return res;
    }

    const std::type_info & getType() override { return typeid(T); }
};

template<class T>
class TaskClassEntry : public ClassEntry {
public:

    TaskClassEntry(const char * d)
    : ClassEntry(core::helper::NameDecoder::decodeClassName(typeid(T)),
                 core::helper::NameDecoder::decodeNamespaceName(typeid(T)),
                 core::helper::NameDecoder::decodeTemplateName(typeid(T)),
                 d) {}

    BaseNode::SPtr create() override {
        BaseNode::SPtr res(new T());
        return res;
    }

    const std::type_info & getType() override { return typeid(T); }
};

template<class T>
class GroupClassEntry : public ClassEntry {
public:

    GroupClassEntry(const char * d)
    : ClassEntry(core::helper::NameDecoder::decodeClassName(typeid(T)),
                 core::helper::NameDecoder::decodeNamespaceName(typeid(T)),
                 core::helper::NameDecoder::decodeTemplateName(typeid(T)),
                 d) {}

    BaseNode::SPtr create() override {
        BaseNode::SPtr res(new T());
        return res;
    }

    const std::type_info & getType() override { return typeid(T); }
};

}
