#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/Context.h>

namespace assist::core {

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
int task_factory = ObjectFactory::register_factory<core::TaskNode>(GenericFactory::create("Task"));
int data_factory = ObjectFactory::register_factory<core::BaseDataNode>(GenericFactory::create("Data"));
int node_factory = ObjectFactory::register_factory<core::BaseNode>(GenericFactory::create("Nodes"));

std::map<size_t, ObjectFactory* > & ObjectFactory::getFactories() {
    return s_factories;
}

const char * ObjectFactory::getObjectDescription(const BaseNode *n) {
    for (auto it=getFactories().cbegin();it!=getFactories().cend();it++) {
        for (auto fit = it->second->iterator();! fit->end();fit->next()) {
            if (fit->getEntry()->isChild(n)) return fit->getEntry()->getDescription();
        }
    }
    return "no description";
}

// BaseNode::SPtr ObjectFactory::setup(BaseNode::SPtr obj, const char * classname,const char * templatename,const char * namespacename,const char * description) {
//     if (obj != NULL) {
//         // obj->m_className = classname;
//         // obj->m_templateName = templatename;
//         // obj->m_namespaceName = namespacename;
//         // obj->m_description = description;


//     }

//     return obj;
// }

}
