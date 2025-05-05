#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/Context.h>

namespace assist::core {

template<class T>
class GenericFactory : public ObjectFactory {
    friend class RegisterObject;
    friend class ObjectFactory;
public:
    void register_entry(ClassEntry::SPtr arg) override {
        m_entries.insert(arg);
    }

    const std::string getName() const override { return m_name; }

    FactoryIterator<core::ClassEntry>::SPtr iterator() const override {
        return FactoryIterator<core::ClassEntry>::SPtr(new DefaultFactoryIterator(m_entries));
    }

    static GenericFactory * create(const std::string & name) {
        return new GenericFactory(name);
    }

private:
    std::set<ClassEntry::SPtr> m_entries;
    std::string m_name;

    GenericFactory(const std::string & n) : m_name(n) {}
};

static std::map<size_t, ObjectFactory* > s_factories;
int task_factory = ObjectFactory::register_factory<core::TaskNode>(GenericFactory<core::TaskNode>::create("Task"));
int data_factory = ObjectFactory::register_factory<core::BaseDataNode>(GenericFactory<core::TaskNode>::create("Data"));
int node_factory = ObjectFactory::register_factory<core::BaseNode>(GenericFactory<core::TaskNode>::create("Nodes"));

std::map<size_t, ObjectFactory* > & ObjectFactory::getFactories() {
    return s_factories;
}


static std::map<std::string, unsigned> s_factory_names;

BaseNode::SPtr ObjectFactory::setup(BaseNode::SPtr obj) {
    if (obj != NULL) {
        obj->m_className = core::helper::NameDecoder::decodeClassName(obj->getTypeInfo());
        obj->m_templateName = core::helper::NameDecoder::decodeTemplateName(obj->getTypeInfo());
        obj->m_namespaceName = core::helper::NameDecoder::decodeNamespaceName(obj->getTypeInfo());

        unsigned id = s_factory_names[obj->m_className]++;
        std::string factory_name = obj->m_className + std::to_string(id);

        while (!assist::core::Context::getRootContext()->isFreeId(factory_name)) {
            id = s_factory_names[obj->m_className]++;
            factory_name = obj->m_className + std::to_string(id);
        }

        obj->d_name.beginEdit().update(factory_name);
        obj->d_name.endEdit();
    }

    return obj;
}

}
