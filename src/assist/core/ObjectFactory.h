#pragma once

#include <string>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/BlockNode.h>

namespace assist::core {

template<class CREATOR>
class FactoryIterator {
public:
    typedef std::shared_ptr<FactoryIterator> SPtr;

    virtual std::shared_ptr<CREATOR> getEntry() = 0;

    virtual void next() = 0;

    virtual bool end() = 0;

};


template<class CONTAINER>
class DefaultFactoryIterator : public FactoryIterator<core::ClassEntry> {
public:
    typedef std::shared_ptr<FactoryIterator<core::ClassEntry>> SPtr;

    DefaultFactoryIterator(const CONTAINER & c) {
        m_iterator = c.cbegin();
        m_end = c.cend();
    }

    core::ClassEntry::SPtr getEntry() override { return *m_iterator; }

    void next() override { m_iterator++; }

    bool end() override { return m_iterator == m_end; }

private:
    typename CONTAINER::const_iterator m_iterator;
    typename CONTAINER::const_iterator m_end;
};

class ObjectFactory {
    friend class Context;
public:

    static inline std::shared_ptr<BaseNode> create(BaseObjectDescription* arg) {
        for (auto it=getFactories().cbegin();it!=getFactories().cend();it++) {
            ClassEntry::SPtr entry = it->second->getEntry(arg);
            if(entry!=NULL) return create(entry);
        }
        return NULL;
    }

    static inline std::shared_ptr<BaseNode> create(ClassEntry::SPtr entry) {
        return create(entry.get());
    }

    static inline std::shared_ptr<BaseNode> create(ClassEntry *  entry) {
        return entry->create();
    }

    static std::map<size_t, ObjectFactory* > & getFactories();

    template<class T,class FACTORY>
    static int register_factory(FACTORY * f) {
        size_t hash = typeid(T).hash_code();
        if (getFactories().find(hash)!=getFactories().cend()) {
            std::cerr << "Error the factory is already registered for type " << core::helper::NameDecoder::decodeFullName(typeid(T)) << std::endl;
            return 1;
        }
        getFactories()[hash] = f;
        return 0;
    }

    template<class T>
    static void register_entry_to_factory(ClassEntry::SPtr entry) {
        size_t hash = typeid(T).hash_code();
        if (getFactories().find(hash)==getFactories().cend()) {
            std::cerr << "Error no factory registered for type " << core::helper::NameDecoder::decodeFullName(typeid(T)) << std::endl;
            return;
        }
        getFactories()[hash]->register_entry(entry);
    }

    virtual const std::string getName() const = 0;

    inline core::ClassEntry::SPtr getEntry(core::BaseObjectDescription* arg) {
        std::string className = arg->className;
        std::string templateName = arg->templateName;
        std::string namespaceName = arg->namespaceName;

        for (auto it=iterator();! it->end();it->next()) {
            if ((className == it->getEntry()->getClassName()) &&
                (templateName.empty() || templateName==it->getEntry()->getTemplateName()) &&
                (namespaceName.empty() || namespaceName==it->getEntry()->getNamespaceName())) {

                return it->getEntry();
            }
        }

        return NULL;
    }

    virtual FactoryIterator<core::ClassEntry>::SPtr iterator() const = 0;

    static const char * getObjectDescription(const Base *n);

private:

    virtual void register_entry(ClassEntry::SPtr arg) = 0;


protected:
    static BaseNode::SPtr setup(BaseNode::SPtr node, const char * name,const char * templatename,const char * namespacename,const char * description);
};

class RegisterObject {
public:

    template<class RealObject>
    RegisterObject& add_task(const char * d) {
        ClassEntry::SPtr entry(new NodeClassEntry<RealObject>(d));
        ObjectFactory::register_entry_to_factory<TaskNode>(entry);
        return *this;
    }

    template<class RealObject>
    RegisterObject& add_data(const char * d) {
        ClassEntry::SPtr entry(new DataClassEntry<RealObject >(d));
        ObjectFactory::register_entry_to_factory<BaseDataNode>(entry);
        return *this;
    }

    template<class RealObject>
    RegisterObject& add_block(const char * d) {
        ClassEntry::SPtr entry(new NodeClassEntry<RealObject >(d));
        ObjectFactory::register_entry_to_factory<BlockNode>(entry);
        return *this;
    }

    template<class RealObject>
    RegisterObject& add_block() {
        ClassEntry::SPtr entry(new NodeClassEntry<RealObject >(RealObject::getDescription()));
        ObjectFactory::register_entry_to_factory<BlockNode>(entry);
        return *this;
    }

    template<class RealObject>
    RegisterObject& add_task() {
        ClassEntry::SPtr entry(new NodeClassEntry<RealObject>(RealObject::getDescription()));
        ObjectFactory::register_entry_to_factory<TaskNode>(entry);
        return *this;
    }

    template<class RealObject>
    RegisterObject& add_data() {
        ClassEntry::SPtr entry(new DataClassEntry<RealObject>(RealObject::getDescription()));
        ObjectFactory::register_entry_to_factory<BaseDataNode>(entry);
        return *this;
    }

    operator int() { return 0; }
};

class RegisterTemplateObject {
public:

    RegisterTemplateObject(const char * d)
    : m_description(d) {}

    template<class RealObject>
    RegisterTemplateObject& add_task() {
        RegisterObject().add_task<RealObject>(m_description);
        return *this;
    }

    template<class RealObject>
    RegisterTemplateObject& add_data() {
        RegisterObject().add_data<RealObject>(m_description);
        return *this;
    }

    template<class RealObject>
    RegisterTemplateObject& add_block() {
        RegisterObject().add_block<RealObject>(m_description);
        return *this;
    }

    operator int() { return 0; }

private:
    const char * m_description;
};

}
