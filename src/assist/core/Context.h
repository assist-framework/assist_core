#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {
class ContextNode;

class Context : public virtual InternalDataOwner {
public:

	static Context * getRootContext();

    void delObject(BaseNode::WPtr obj);

    void delData(BaseDataNode::WPtr dn) {
        auto it = dn.lock();
        if (!it) return;
        m_data.erase(it);
    }

    void delTask(TaskNode::WPtr tn) {
        auto it = tn.lock();
        if (!it) return;
        m_tasks.erase(it);
    }

    void delContext(std::weak_ptr<ContextNode> cn);

    void clear() ;

    bool empty() {
        return !(m_data.size() + m_tasks.size() + m_contexts.size());
    }

    const std::set<BaseDataNode::SPtr> & getDatas() const { return m_data; }

    const std::set<TaskNode::SPtr> & getTasks() const { return m_tasks; }

    const std::set<std::shared_ptr<ContextNode> > & getContexts() const { return m_contexts; }


    BaseNode::WPtr createObject(BaseObjectDescription* arg) {
        BaseNode::SPtr obj = core::ObjectFactory::createObject(arg);
        if (obj) addObject(obj);
        return obj;
    }

    BaseDataNode::WPtr createData(BaseObjectDescription* arg) {
        BaseDataNode::SPtr obj = core::ObjectFactory::createData(arg);
        if (obj) addObject(obj);
        return obj;
    }

    TaskNode::WPtr createTask(BaseObjectDescription* arg) {
        TaskNode::SPtr obj = core::ObjectFactory::createTask(arg);
        if (obj) addObject(obj);
        return obj;
    }

    std::weak_ptr<ContextNode> createContext(BaseObjectDescription* arg);

    virtual InternalDataContainer & internalData() { return m_internalDatas; }

    virtual const InternalDataContainer & internalData() const { return m_internalDatas; }

    bool isObjectInLocalContext(BaseNode::WPtr obj);

    bool isObjectInGlobalContext(BaseNode::WPtr obj);

    void addObject(BaseNode::SPtr obj);


    //GETTERS
    // ---- >
    BaseNode::WPtr getLocalObject(std::string name) ;

    BaseNode::WPtr getGlobalObject(std::string name) ;

    BaseNode::WPtr getLocalObject(size_t id) ;

    BaseNode::WPtr getGlobalObject(size_t id) ;

    BaseDataNode::WPtr getLocalData(size_t id) {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
            if ((*it)->getId() == id) return *it;
        }
        return BaseDataNode::WPtr();
    }

    BaseDataNode::WPtr getLocalData(std::string name) {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
            if ((*it)->getName() == name) return *it;
        }
        return BaseDataNode::WPtr();
    }

    TaskNode::WPtr getLocalTask(size_t id) {
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
            if ((*it)->getId() == id) return *it;
        }
        return TaskNode::WPtr();
    }

    TaskNode::WPtr getLocalTask(std::string name) {
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
            if ((*it)->getName() == name) return *it;
        }
        return TaskNode::WPtr();
    }

    std::weak_ptr<ContextNode> getLocalContext(size_t id);

    std::weak_ptr<ContextNode> getLocalContext(std::string id);

    BaseDataNode::WPtr getGlobalData(size_t id);

    BaseDataNode::WPtr getGlobalData(std::string name);

    TaskNode::WPtr getGlobalTask(size_t id);

    TaskNode::WPtr getGlobalTask(std::string name);

    std::weak_ptr<ContextNode> getGlobalContext(size_t id);

    std::weak_ptr<ContextNode> getGlobalContext(std::string id);

    //GETTERS
    // < ----

	const std::type_info& getTypeInfo() const {
        return typeid(Context);
    }

protected:
    Context()
    : m_internalDatas(this) {}

	InternalDataContainer m_internalDatas;


private:
    std::set<BaseDataNode::SPtr > m_data;
    std::set<TaskNode::SPtr > m_tasks;
    std::set<std::shared_ptr<ContextNode>> m_contexts;


};

}
