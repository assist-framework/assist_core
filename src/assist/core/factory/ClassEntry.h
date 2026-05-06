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
    typedef std::shared_ptr<BaseNode> CreationType;

    ClassEntry(const char * d)
    : _description(d) {}

    virtual ~ClassEntry() {}

    virtual std::string getClassName() const = 0;

    virtual std::string getTemplateName() const = 0;

    virtual std::string getNamespaceName() const = 0;

    virtual const std::type_info & getType() = 0;

    virtual bool isChild(const core::Base *) const = 0;

    virtual std::shared_ptr<BaseNode> create() = 0;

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

    virtual ~DataClassEntry() {}

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(T)); }

    std::string getTemplateName() const override { return core::helper::NameDecoder::decodeTemplateName(typeid(T)); }

    std::string getNamespaceName() const override { return core::helper::NameDecoder::decodeNamespaceName(typeid(T)); }

    std::shared_ptr<BaseNode> create() override {
        std::shared_ptr<BaseNode> res(new core::DataNode<T>());
        res->finalize();
        return res;
    }

    const std::type_info & getType() override { return typeid(T); }

    bool isChild(const core::Base * n) const override { return dynamic_cast<const core::DataNode<T>*>(n); }
};

template<class T>
class NodeClassEntry : public ClassEntry {
public:

    NodeClassEntry(const char * d)
    : ClassEntry(d) {}

    virtual ~NodeClassEntry() {}

    std::shared_ptr<BaseNode> create() override {
        std::shared_ptr<BaseNode> res(new T());
        res->finalize();
        return res;
    }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(T)); }

    std::string getTemplateName() const override { return core::helper::NameDecoder::decodeTemplateName(typeid(T)); }

    std::string getNamespaceName() const override { return core::helper::NameDecoder::decodeNamespaceName(typeid(T)); }

    const std::type_info & getType() override { return typeid(T); }

    static inline NodeClassEntry create_node_entry(const char * description) {
        return NodeClassEntry(description);
    }

    virtual bool isChild(const core::Base * node) const override { return dynamic_cast<const T*>(node); }
};

}
