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

    const std::set<BaseDataNode *> & getDatas() const { return m_data; }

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


    //GETTERS
    // ---- >
    BaseNode * getLocalObject(std::string name) ;

    BaseNode * getGlobalObject(std::string name) ;

    BaseNode * getLocalObject(size_t id) ;

    BaseNode * getGlobalObject(size_t id) ;

    BaseDataNode * getLocalData(size_t id) {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
            if ((*it)->getId() == id) return *it;
        }
        return NULL;
    }

    BaseDataNode * getLocalData(std::string name) {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
            if ((*it)->getName() == name) return *it;
        }
        return NULL;
    }

    TaskNode * getLocalTask(size_t id) {
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
            if ((*it)->getId() == id) return *it;
        }
        return NULL;
    }

    TaskNode * getLocalTask(std::string name) {
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
            if ((*it)->getName() == name) return *it;
        }
        return NULL;
    }

    ContextNode * getLocalContext(size_t id);

    ContextNode * getLocalContext(std::string id);

    BaseDataNode * getGlobalData(size_t id);

    BaseDataNode * getGlobalData(std::string name);

    TaskNode * getGlobalTask(size_t id);

    TaskNode * getGlobalTask(std::string name);

    ContextNode * getGlobalContext(size_t id);

    ContextNode * getGlobalContext(std::string id);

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
    std::set<BaseDataNode* > m_data;
    std::set<TaskNode* > m_tasks;
    std::set<ContextNode* > m_contexts;


};

}
