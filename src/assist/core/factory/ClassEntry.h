#pragma once

#include <string>
#include <memory>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/nodes/DataNode.h>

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
    , _description(d) {}

    const std::string _className;
    const std::string _namespaceName;
    const std::string _templateName;
    const char * _description;

    virtual const std::type_info & getType() = 0;

private:
    virtual BaseNode::SPtr create() = 0;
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
class NodeClassEntry : public ClassEntry {
public:

    NodeClassEntry(const char * d)
    : ClassEntry(core::helper::NameDecoder::decodeClassName(typeid(T)),
                 core::helper::NameDecoder::decodeNamespaceName(typeid(T)),
                 core::helper::NameDecoder::decodeTemplateName(typeid(T)),
                 d) {}

    BaseNode::SPtr create() override {
        BaseNode::SPtr res(new T());
        return res;
    }

    const std::type_info & getType() override { return typeid(T); }

    static inline NodeClassEntry create_node_entry(const char * description) {
        return NodeClassEntry(description);
    }
};

}
