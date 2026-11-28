#pragma once

#include <string>
#include <iostream>
#include <algorithm>
#include <vector>
#include <type_traits>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/BlockNode.h>

namespace assist::core {

class ObjectFactoryBase {
    friend class Context;
public:

    static inline std::shared_ptr<BaseNode> create(BaseObjectDescription* arg) {
        // Context-free creation is deliberately restricted to the default
        // factory. Specialized families are visible only through a container
        // that explicitly permits them.
        auto * factory = getFactory<TaskNode>();
        return factory && factory->getEntry(arg)
            ? create(factory->getEntry(arg))
            : nullptr;
    }

    // A context is a hard creation boundary: only its declared factories may
    // instantiate children.  Falling back to the default factory here would
    // let arbitrary scene components leak into typed blocks.
    static inline std::shared_ptr<BaseNode> create(
        BaseObjectDescription* arg, const ContainerContext* context) {
        if (context) {
            for (auto* factory : getCreationFactories(context)) {
                if (auto* entry = factory->getEntry(arg))
                    return create(entry);
            }
            return nullptr;
        }
        return create(arg);
    }

    static inline std::shared_ptr<BaseNode> create(ClassEntry *  entry) {
        return entry->create();
    }

    // Registry includes any number of plugin-defined factories.
    static std::map<size_t, ObjectFactoryBase* > & getFactories();

    template<class Tag>
    static size_t factory_id() { return typeid(Tag).hash_code(); }

    static ObjectFactoryBase* getFactory(size_t id) {
        auto& all = getFactories();
        auto it = all.find(id);
        return it == all.end() ? nullptr : it->second;
    }

    template<class Tag>
    static ObjectFactoryBase* getFactory() { return getFactory(factory_id<Tag>()); }

    // Named, plugin-extensible creation families.
    template<class Tag>
    static int register_named_factory(const std::string& name) {
        if (getFactory<Tag>()) return 0;
        return register_factory<Tag>(createNamedFactory(name));
    }

    static std::vector<ObjectFactoryBase*> getCreationFactories(const ContainerContext* context);
    static bool allows(const ClassEntry* entry, const ContainerContext* context);
    static bool allows(const BaseNode* node, const ContainerContext* context);

    template<class T,class FACTORY>
    static int register_factory(FACTORY * f) {
        size_t hash = typeid(T).hash_code();
        if (getFactories().find(hash)!=getFactories().cend()) {
            std::cerr << "[ObjectFactoryBase] A factory is already registered for base type " << typeid(T) << "." << std::endl;
            return 1;
        }
        getFactories()[hash] = f;
        return 0;
    }

    template<class T>
    static void register_entry_to_factory(ClassEntry::SPtr entry) {
        size_t hash = typeid(T).hash_code();
        if (getFactories().find(hash)==getFactories().cend()) {
            std::cerr << "[ObjectFactoryBase] Cannot register the component because no factory exists for base type " << typeid(T) << "." << std::endl;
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

    bool contains(const ClassEntry* entry) const {
        if (!entry) return false;
        for (auto* candidate : entries())
            if (candidate == entry || candidate->getType() == entry->getType())
                return true;
        return false;
    }

    static const char * getObjectDescription(const Base *n);

private:
    static ObjectFactoryBase* createNamedFactory(const std::string& name);
    virtual void register_entry(ClassEntry::SPtr arg) = 0;


protected:
    static BaseNode::SPtr setup(BaseNode::SPtr node, const char * name,const char * templatename,const char * namespacename,const char * description);
};



namespace detail {

template<class Tag, class = void>
struct CreationFactoryName {
    static std::string get() {
        return helper::NameDecoder::decodeClassName(typeid(Tag));
    }
};

template<class Tag>
struct CreationFactoryName<Tag, std::void_t<decltype(Tag::getFactoryName())>> {
    static std::string get() { return Tag::getFactoryName(); }
};

template<class T, class = void>
struct HasDescription : std::false_type {};

template<class T>
struct HasDescription<T, std::void_t<decltype(T::getDescription())>> : std::true_type {};

// Components and blocks belong to an object factory.
template<class Family>
class ObjectRegistration {
public:
    template<class T>
    ObjectRegistration& add(const char* description) {
        static_assert(std::is_base_of_v<BaseNode, T>,
                      "RegisterObject requires a BaseNode component; use RegisterData for data");
        auto entry = std::make_shared<NodeClassEntry<T>>(description);
        if constexpr (std::is_same_v<Family, TaskNode>) {
            ObjectFactoryBase::register_entry_to_factory<TaskNode>(entry);
        } else {
            ObjectFactoryBase::register_named_factory<Family>(
                CreationFactoryName<Family>::get());
            ObjectFactoryBase::register_entry_to_factory<Family>(entry);
        }
        return *this;
    }

    template<class T>
    ObjectRegistration& add() {
        return add<T>(T::getDescription());
    }

    operator int() const { return 0; }
};

// RegisterData creates DataClassEntry registrations in the same family
// registry as RegisterObject.
template<class Family>
class DataRegistration {
public:
    template<class T>
    DataRegistration& add(const char* description) {
        static_assert(!std::is_base_of_v<BaseNode,T>,
                      "RegisterData requires a data type, not a BaseNode");
        auto entry=std::make_shared<DataClassEntry<T>>(description);
        if constexpr (std::is_same_v<Family,TaskNode>) {
            ObjectFactoryBase::register_entry_to_factory<TaskNode>(entry);
        } else {
            ObjectFactoryBase::register_named_factory<Family>(
                CreationFactoryName<Family>::get());
            ObjectFactoryBase::register_entry_to_factory<Family>(entry);
        }
        return *this;
    }

    template<class T>
    DataRegistration& add() {
        return add<T>(T::getDescription());
    }

    operator int() const { return 0; }
};

} // namespace detail

// Historical default-factory syntax. Components, blocks and data share the
// same registry but retain distinct entry types.
class ObjectFactory : public ObjectFactoryBase {
public:
    static detail::DataRegistration<TaskNode> RegisterData() { return {}; }

    template<class T>
    static int RegisterData(const char* description) {
        return detail::DataRegistration<TaskNode>{}.template add<T>(description);
    }

    template<class T>
    static int RegisterData() {
        if constexpr (detail::HasDescription<T>::value)
            return RegisterData<T>(T::getDescription());
        else
            return RegisterData<T>(typeid(T).name());
    }

    static detail::ObjectRegistration<TaskNode> RegisterObject() { return {}; }

    template<class T>
    static int RegisterObject(const char* description) {
        return detail::ObjectRegistration<TaskNode>{}.template add<T>(description);
    }

    template<class T>
    static int RegisterObject() {
        if constexpr (detail::HasDescription<T>::value)
            return RegisterObject<T>(T::getDescription());
        else
            return RegisterObject<T>(typeid(T).name());
    }
};

// Specialized object factory selected by the containing context.
template<class Family>
class ObjectFactoryFor : public ObjectFactory {
public:
    static detail::DataRegistration<Family> RegisterData() { return {}; }

    template<class T>
    static int RegisterData(const char* description) {
        return detail::DataRegistration<Family>{}.template add<T>(description);
    }

    template<class T>
    static int RegisterData() {
        if constexpr (detail::HasDescription<T>::value)
            return RegisterData<T>(T::getDescription());
        else
            return RegisterData<T>(typeid(T).name());
    }

    static detail::ObjectRegistration<Family> RegisterObject() { return {}; }

    template<class T>
    static int RegisterObject(const char* description) {
        return detail::ObjectRegistration<Family>{}.template add<T>(description);
    }

    template<class T>
    static int RegisterObject() {
        if constexpr (detail::HasDescription<T>::value)
            return RegisterObject<T>(T::getDescription());
        else
            return RegisterObject<T>(typeid(T).name());
    }
};

} // namespace assist::core
