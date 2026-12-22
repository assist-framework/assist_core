#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <algorithm>
#include <map>
#include <set>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/Context.h>

namespace assist::core {

class GenericFactory : public ObjectFactoryBase {
    friend class RegisterObject;
    friend class ObjectFactoryBase;
public:
    void register_entry(ClassEntry::SPtr arg) override {
        m_entries.insert(arg);
    }

    const std::string getName() const override { return m_name; }

    Iterable<core::ClassEntry> entries() const override {
        return makeContainerIterable<core::ClassEntry>(m_entries);
    }

    static GenericFactory * create(const std::string & name) {
        return new GenericFactory(name);
    }

private:
    std::set<ClassEntry::SPtr> m_entries;
    std::string m_name;

    GenericFactory(const std::string & n) : m_name(n) {}
};

std::map<size_t, ObjectFactoryBase* > & ObjectFactoryBase::getFactories() {
    // Initialize the built-in factories on first use. Plugin components are
    // commonly registered by translation-unit static initializers, whose
    // order relative to namespace-scope variables in this file is unspecified.
    // A function-local static guarantees that Task and Data exist before any
    // registration attempts to use them.
    static std::map<size_t, ObjectFactoryBase*> factories = [] {
        std::map<size_t, ObjectFactoryBase*> result;
        result.emplace(ObjectFactoryBase::factory_id<core::TaskNode>(),
                       GenericFactory::create("Objects and Data"));
        return result;
    }();
    return factories;
}

ObjectFactoryBase* ObjectFactoryBase::createNamedFactory(const std::string& name) {
    return GenericFactory::create(name);
}

std::vector<size_t> ContainerContext::getCreationFactoryTypes() const {
    return {ObjectFactoryBase::factory_id<TaskNode>()};
}

std::vector<ObjectFactoryBase*> ObjectFactoryBase::getCreationFactories(const ContainerContext* context) {
    std::vector<ObjectFactoryBase*> result;
    if (!context) return result;
    for (size_t id : context->getCreationFactoryTypes()) {
        if (auto* factory = getFactory(id))
            if (std::find(result.begin(), result.end(), factory) == result.end())
                result.push_back(factory);
    }
    return result;
}

bool ObjectFactoryBase::allows(const ClassEntry* entry, const ContainerContext* context) {
    for (auto* factory : getCreationFactories(context))
        if (factory->contains(entry)) return true;
    return false;
}

bool ObjectFactoryBase::allows(const BaseNode* node, const ContainerContext* context) {
    if (!node || !context) return false;
    for (auto* factory : getCreationFactories(context))
        for (auto* entry : factory->entries())
            // Reparenting is a factory/category decision about the concrete
            // component. A polymorphic isChild/dynamic_cast check would let a
            // broad root entry such as GroupNode accept every specialized
            // block derived from it.
            if (entry->getType()==typeid(*node)) return true;
    return false;
}

const char * ObjectFactoryBase::getObjectDescription(const Base *n) {
    if (!n) return "no description";

    // Descriptions belong to the concrete class that was registered in the
    // factory.  Walking every entry with isChild() used a cross-plugin
    // dynamic_cast for each tooltip query.  Besides returning an arbitrary
    // base-class description, that traversal is unsafe while plugin RTTI is
    // being registered during GUI start-up and was the source of intermittent
    // node-editor crashes.  Exact type lookup is deterministic and is the same
    // rule used by allows(BaseNode*, ContainerContext*).
    const std::type_info& concreteType = typeid(*n);
    for (auto it=getFactories().cbegin();it!=getFactories().cend();it++) {
        for (auto e : it->second->entries()) {
            if (e->getType() == concreteType) return e->getDescription();
        }
    }
    return "no description";
}

}
