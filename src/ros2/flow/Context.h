#pragma once

#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/DataNode.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {
class Context {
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
        BaseNode * obj = flow::ObjectFactory::getInstance()->createObject(arg);
        addObject(obj);
        return obj;
    }

    BaseNode * createObject(const ClassEntry & entry) {
        BaseNode * obj = flow::ObjectFactory::getInstance()->createObject(entry);
        addObject(obj);
        return obj;
    }


	virtual InternalDataContainer & internalData() { return m_internalDatas; };
	virtual const InternalDataContainer & internalData() const { return m_internalDatas; };


private:
    Context() {}

    std::set<BaseDataNode* > m_data;
    std::set<TaskNode* > m_tasks;

	InternalDataContainer m_internalDatas;

    void addObject(BaseNode * obj) {
        if (BaseDataNode* bd = dynamic_cast<BaseDataNode*>(obj)) {
            m_data.insert(bd);
        } else if (TaskNode * tn = dynamic_cast<TaskNode*>(obj)) {
            m_tasks.insert(tn);
        }
    }
};

}
