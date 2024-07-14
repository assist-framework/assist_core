#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/model/DataNode.h>

namespace assist::core {

class FactoryIterator {
public:
    typedef std::shared_ptr<FactoryIterator> SPtr;

    virtual ClassEntry::SPtr get() = 0;

    virtual void next() = 0;

    virtual bool end() = 0;
};

template<class CONTAINER>
class DefaultFactoryIterator : public FactoryIterator {
public:
    typedef std::shared_ptr<FactoryIterator> SPtr;

    DefaultFactoryIterator(const CONTAINER & c) {
        m_iterator = c.cbegin();
        m_end = c.cend();
    }

    ClassEntry::SPtr get() override { return *m_iterator; }

    void next() override { m_iterator++; }

    bool end() override { return m_iterator == m_end; }

private:
    typename CONTAINER::const_iterator m_iterator;
    typename CONTAINER::const_iterator m_end;
};

class ObjectFactory {
    friend class Context;
public:

    static inline BaseNode::SPtr create(BaseObjectDescription* arg) {
        for (auto it=getFactories().cbegin();it!=getFactories().cend();it++) {
            ClassEntry::SPtr entry = it->second->getEntry(arg);
            if(entry!=NULL) return create(entry);
        }
        return NULL;
    }

    static inline BaseNode::SPtr create(ClassEntry::SPtr entry) {
        BaseNode::SPtr res = entry->create();
        if (res == NULL) return NULL;
        res->setup();
        return res;
    }

    template<class T>
    static inline BaseNode::SPtr create() {
        BaseNode::SPtr res = BaseNode::SPtr(new T());
        res->setup();

//        res->m_className = entry->_className;
//        res->m_templateName = entry->_templateName;
//        res->m_namespaceName = entry->_namespaceName;

        return res;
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
            core::ClassEntry::SPtr entry = it->get();

            if ((className == entry->_className) &&
                (templateName.empty() || templateName==entry->_templateName) &&
                (namespaceName.empty() || namespaceName==entry->_namespaceName)) {

                return entry;
            }
        }

        return NULL;
    }

    virtual FactoryIterator::SPtr iterator() const = 0;

    virtual bool hasTask() const = 0;

    virtual bool hasData() const = 0;

private:

    virtual void register_entry(ClassEntry::SPtr arg) = 0;

};


class RegisterObject {
public:

    RegisterObject(const std::string& /*description*/) {}

    template<class RealObject>
    RegisterObject& add_task() {
        ClassEntry::SPtr entry(new TaskClassEntry<RealObject>());
        ObjectFactory::register_entry_to_factory<TaskNode>(entry);
        return *this;
    }

    template<class RealObject>
    RegisterObject& add_data() {
        ClassEntry::SPtr entry(new DataClassEntry<RealObject >());
        ObjectFactory::register_entry_to_factory<BaseDataNode>(entry);
        return *this;
    }

    template<class RealObject>
    RegisterObject& add_group() {
        ClassEntry::SPtr entry(new GroupClassEntry<RealObject >());
        ObjectFactory::register_entry_to_factory<GroupNode>(entry);
        return *this;
    }

    operator int() { return 0; }

};

}
