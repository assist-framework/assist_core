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

    ClassEntry(const char * d)
    : _description(d) {}

    virtual std::string getClassName() const = 0;

    virtual std::string getTemplateName() const = 0;

    virtual std::string getNamespaceName() const = 0;

    virtual const std::type_info & getType() = 0;

    virtual bool isChild(const core::BaseNode *) const = 0;

    virtual BaseNode::SPtr create() = 0;

    const char * getDescription() const { return _description; }

private:
    const char * _description;
};

template<class T>
class DataClassEntry : public ClassEntry {
public:

    DataClassEntry(const char * d)
    : ClassEntry(d)
    {}


    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(T)); }

    std::string getTemplateName() const override { return core::helper::NameDecoder::decodeTemplateName(typeid(T)); }

    std::string getNamespaceName() const override { return core::helper::NameDecoder::decodeNamespaceName(typeid(T)); }

    BaseNode::SPtr create() override {
        BaseNode::SPtr res(new core::DataNode<T>());
        res->validate_node();
        return res;
    }

    const std::type_info & getType() override { return typeid(T); }

    bool isChild(const core::BaseNode * n) const override { return dynamic_cast<const core::DataNode<T>*>(n); }
};

template<class T>
class NodeClassEntry : public ClassEntry {
public:

    NodeClassEntry(const char * d)
    : ClassEntry(d) {}

    BaseNode::SPtr create() override {
        BaseNode::SPtr res(new T());
        res->validate_node();
        return res;
    }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(T)); }

    std::string getTemplateName() const override { return core::helper::NameDecoder::decodeTemplateName(typeid(T)); }

    std::string getNamespaceName() const override { return core::helper::NameDecoder::decodeNamespaceName(typeid(T)); }

    const std::type_info & getType() override { return typeid(T); }

    static inline NodeClassEntry create_node_entry(const char * description) {
        return NodeClassEntry(description);
    }

    virtual bool isChild(const core::BaseNode * node) const { return dynamic_cast<const T*>(node); }
};

}
