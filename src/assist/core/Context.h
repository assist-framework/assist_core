#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

class Context : public virtual InternalDataOwner {
public:

	static Context * getRootContext();

    void delObject(BaseNode * obj) {
        if (BaseDataNode* dn = dynamic_cast<BaseDataNode*>(obj)) delData(dn);
        else if (TaskNode * tn = dynamic_cast<TaskNode*>(obj)) delTask(tn);
    }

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


    BaseNode * findObject(std::string name) {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
            if ((*it)->getName() == name) {
                return (*it);
            }
        }
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
            if ((*it)->getName() == name) {
                return (*it);
            }
        }
        return NULL;
    }

    void clear() {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) delete *it;
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) delete *it;
        m_data.clear();
        m_tasks.clear();
    }

    bool empty() {
        return !(m_data.size() + m_tasks.size());
    }

    const std::set<BaseDataNode *> & getData() const { return m_data; }

    const std::set<TaskNode *> & getTasks() const { return m_tasks; }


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

    virtual InternalDataContainer & internalData() { return m_internalDatas; }

    virtual const InternalDataContainer & internalData() const { return m_internalDatas; }

	bool isObjectInContext(BaseNode * obj)
	{
		if (BaseDataNode* bd = dynamic_cast<BaseDataNode*>(obj)) {
			return m_data.find(bd) != m_data.cend();
		} else if (TaskNode * tn = dynamic_cast<TaskNode*>(obj)) {
			return m_tasks.find(tn) != m_tasks.cend();
		}

        return false;
	}

	void addObject(BaseNode * obj) {
		if (BaseDataNode* bd = dynamic_cast<BaseDataNode*>(obj)) {
			m_data.insert(bd);
		} else if (TaskNode * tn = dynamic_cast<TaskNode*>(obj)) {
			m_tasks.insert(tn);
		}
    }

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

    BaseNode * getObject(size_t id) {
        BaseNode * res;
        if ((res = getData(id))) return res;
        else if ((res = getTask(id))) return res;
        return NULL;
    }

    const std::type_info& getTypeInfo() const {
        return typeid(Context);
    }

private:
    Context()
    : m_internalDatas(this) {}

    std::set<BaseDataNode* > m_data;
    std::set<TaskNode* > m_tasks;

    InternalDataContainer m_internalDatas;

};

}
