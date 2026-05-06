#pragma once

#include <string>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/BlockNode.h>

namespace assist::core {

class ObjectFactory {
    friend class Context;
public:

    static inline std::shared_ptr<BaseNode> create(BaseObjectDescription* arg) {
        for (auto it=getFactories().cbegin();it!=getFactories().cend();it++) {
            ClassEntry * entry = it->second->getEntry(arg);
            if(entry!=NULL) return create(entry);
        }
        return NULL;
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

    inline core::ClassEntry * getEntry(core::BaseObjectDescription* arg) {
        std::string className = arg->className;
        std::string templateName = arg->templateName;
        std::string namespaceName = arg->namespaceName;

        for (auto e : entries()) {
            if ((className == e->getClassName()) &&
                (templateName.empty() || templateName==e->getTemplateName()) &&
                (namespaceName.empty() || namespaceName==e->getNamespaceName())) {

                return e;
            }
        }

        return NULL;
    }

    virtual Iterable<core::ClassEntry> entries() const = 0;

    static const char * getObjectDescription(const Base *n);

    class RegisterObject {
    public:

        template<class RealObject>
        RegisterObject& add(const char * d) {
            ClassEntry::SPtr entry(new NodeClassEntry<RealObject>(d));
            ObjectFactory::register_entry_to_factory<TaskNode>(entry);
            return *this;
        }

        template<class RealObject>
        RegisterObject& add() {
            ClassEntry::SPtr entry(new NodeClassEntry<RealObject>(RealObject::getDescription()));
            ObjectFactory::register_entry_to_factory<TaskNode>(entry);
            return *this;
        }

        operator int() { return 0; }
    };

    class RegisterData {
    public:

        template<class RealObject>
        RegisterData& add(const char * d) {
            ClassEntry::SPtr entry(new DataClassEntry<RealObject >(d));
            ObjectFactory::register_entry_to_factory<BaseDataNode>(entry);
            return *this;
        }

        template<class RealObject>
        RegisterData& add() {
            ClassEntry::SPtr entry(new DataClassEntry<RealObject>(RealObject::getDescription()));
            ObjectFactory::register_entry_to_factory<BaseDataNode>(entry);
            return *this;
        }

        operator int() { return 0; }
    };

    class RegisterBlock {
    public:

        template<class RealObject>
        RegisterBlock& add(const char * d) {
            ClassEntry::SPtr entry(new NodeClassEntry<RealObject >(d));
            ObjectFactory::register_entry_to_factory<BlockNode>(entry);
            return *this;
        }

        template<class RealObject>
        RegisterBlock& add() {
            ClassEntry::SPtr entry(new NodeClassEntry<RealObject >(RealObject::getDescription()));
            ObjectFactory::register_entry_to_factory<BlockNode>(entry);
            return *this;
        }

        operator int() { return 0; }
    };

private:

    virtual void register_entry(ClassEntry::SPtr arg) = 0;


protected:
    static BaseNode::SPtr setup(BaseNode::SPtr node, const char * name,const char * templatename,const char * namespacename,const char * description);
};



}
