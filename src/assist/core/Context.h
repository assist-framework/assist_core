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

    void delObject(BaseNode * obj);

    void delData(BaseDataNode * dn) {
        auto it = m_data.find(dn);
        if (it == m_data.cend()) return;
        m_data.erase(it);
        delete dn;
    }

    void delTask(TaskNode * tn) {
        auto it = m_tasks.find(tn);
        if (it == m_tasks.cend()) return;
        m_tasks.erase(it);
        delete tn;
    }

    void delContext(ContextNode * cn) {
        auto it = m_contexts.find(cn);
        if (it == m_contexts.cend()) return;
		m_contexts.erase(it);
        delete cn;
    }


    BaseNode * findObject(std::string name) ;

    void clear() {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) delete *it;
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) delete *it;
        for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) delete *it;
        m_data.clear();
        m_tasks.clear();
		m_contexts.clear();
    }

    bool empty() {
        return !(m_data.size() + m_tasks.size() + m_contexts.size());
    }

    const std::set<BaseDataNode *> & getData() const { return m_data; }

    const std::set<TaskNode *> & getTasks() const { return m_tasks; }

    const std::set<ContextNode* > & getContexts() const { return m_contexts; }


    BaseNode * createObject(BaseObjectDescription* arg) {
        BaseNode * obj = core::ObjectFactory::createObject(arg);
        if (obj) addObject(obj);
        return obj;
    }

    BaseDataNode * createData(BaseObjectDescription* arg) {
        BaseDataNode * obj = core::ObjectFactory::createData(arg);
        if (obj) addObject(obj);
        return obj;
    }

    TaskNode * createTask(BaseObjectDescription* arg) {
        TaskNode * obj = core::ObjectFactory::createTask(arg);
        if (obj) addObject(obj);
        return obj;
    }

	ContextNode * createContext(BaseObjectDescription* arg);

    virtual InternalDataContainer & internalData() { return m_internalDatas; }

    virtual const InternalDataContainer & internalData() const { return m_internalDatas; }

	bool isObjectInLocalContext(BaseNode * obj);

	bool isObjectInGlobalContext(BaseNode * obj);

	void addObject(BaseNode * obj);


    BaseDataNode * getData(size_t id) {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
            if ((*it)->getId() == id) return *it;
        }
        return NULL;
    }

    TaskNode * getTask(size_t id) {
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
            if ((*it)->getId() == id) return *it;
        }
        return NULL;
    }

    BaseNode * getObject(size_t id);

	ContextNode * getContext(size_t id);

	const std::type_info& getTypeInfo() const {
        return typeid(Context);
    }

protected:
    Context()
    : m_internalDatas(this) {}

private:
    std::set<BaseDataNode* > m_data;
    std::set<TaskNode* > m_tasks;
    std::set<ContextNode* > m_contexts;

    InternalDataContainer m_internalDatas;

};

}
