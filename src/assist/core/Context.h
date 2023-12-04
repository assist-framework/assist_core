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

    void delObject(BaseNode::SPtr obj);

    void delObject(BaseNode * obj);

    void delTask(BaseDataNode * tn) {
        for (auto it=m_data.begin();it!=m_data.end();it++) {
            if ((*it).get() == tn) {
                BaseDataNode::SPtr tmp = (*it);// copy reference to remove the data before deleting it
                m_data.erase(it);
                tmp = NULL;
                return;
            }
        }
    }

    void delData(BaseDataNode::SPtr dn) {
        BaseDataNode::SPtr tmp = dn;// copy reference to remove the data before deleting it
        m_data.erase(dn);
        tmp = NULL;
    }

    void delTask(TaskNode * tn) {
        for (auto it=m_tasks.begin();it!=m_tasks.end();it++) {
            if ((*it).get() == tn) {
                TaskNode::SPtr tmp = (*it);// copy reference to remove the data before deleting it
                m_tasks.erase(it);
                tmp = NULL;
                return;
            }
        }
    }

    void delTask(TaskNode::SPtr tn) {
        TaskNode::SPtr tmp = tn;// copy reference to remove the data before deleting it
        m_tasks.erase(tn);
        tmp = NULL;
    }

    void clear() ;

    bool empty() {
        return !(m_data.size() + m_tasks.size());
    }

    const std::set<BaseDataNode::SPtr> & getDatas() const { return m_data; }

    const std::set<TaskNode::SPtr> & getTasks() const { return m_tasks; }

    BaseDataNode::WPtr createData(BaseObjectDescription* arg) {
        for(auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
            core::ObjectFactory * factory = it->second;
            if (!factory->hasData()) continue;

            BaseNode::SPtr obj = factory->create(arg);
            if (BaseDataNode::SPtr data = std::dynamic_pointer_cast<BaseDataNode>(obj)) {
                m_data.insert(data);
                return data;
            }
        }

        return BaseDataNode::WPtr();
    }

    void addTask(TaskNode::SPtr t) {
        if (t==NULL) return;
        m_tasks.insert(t);
    }

    TaskNode::WPtr createTask(BaseObjectDescription* arg) {
        for(auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
            core::ObjectFactory * factory = it->second;
            if (!factory->hasTask()) continue;

            BaseNode::SPtr obj = factory->create(arg);
            if (TaskNode::SPtr task = std::dynamic_pointer_cast<TaskNode>(obj)) {
                m_tasks.insert(task);
                return task;
            }
        }

        return TaskNode::WPtr();
    }

    BaseNode::WPtr createObject(BaseObjectDescription* arg) {
//        BaseNode::SPtr obj = core::ObjectFactory::create(arg);

        for(auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
            core::ObjectFactory * factory = it->second;

            BaseNode::SPtr obj = factory->create(arg);

            if (BaseDataNode::SPtr data = std::dynamic_pointer_cast<BaseDataNode>(obj)) {
                m_data.insert(data);
                return data;
            }

            if (TaskNode::SPtr task = std::dynamic_pointer_cast<TaskNode>(obj)) {
                m_tasks.insert(task);
                return task;
            }
        }

        return BaseNode::WPtr();
    }

    virtual InternalDataContainer & internalData() { return m_internalDatas; }

    virtual const InternalDataContainer & internalData() const { return m_internalDatas; }

    //GETTERS
    // ---- >
    BaseNode::WPtr getObject(std::string name) ;

    BaseNode::WPtr getObject(size_t id) ;

    BaseDataNode::WPtr getData(size_t id) {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
            if ((*it)->getId() == id) return *it;
        }
        return BaseDataNode::WPtr();
    }

    BaseDataNode::WPtr getData(std::string name) {
        for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
            if ((*it)->getName() == name) return *it;
        }
        return BaseDataNode::WPtr();
    }

    TaskNode::WPtr getTask(size_t id) {
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
            if ((*it)->getId() == id) return *it;
        }
        return TaskNode::WPtr();
    }

    TaskNode::WPtr getTask(std::string name) {
        for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
            if ((*it)->getName() == name) return *it;
        }
        return TaskNode::WPtr();
    }

    //GETTERS
    // < ----

	const std::type_info& getTypeInfo() const {
        return typeid(Context);
    }

    inline bool loadXML(const std::string & fn/*, bool initAsynch = false*/) {
        return loadXML(fn,this/*,initAsynch*/);
    }

    inline bool loadView(const std::string & fn) {
        return loadView(fn,this);
    }

    inline bool saveXML(const std::string & fn) {
        return saveXML(fn,this);
    }

    inline bool saveView(const std::string & fn) {
        return saveView(fn,this);
    }

protected:
    Context()
    : m_internalDatas(this) {}

	InternalDataContainer m_internalDatas;


private:
    std::set<BaseDataNode::SPtr > m_data;
    std::set<TaskNode::SPtr > m_tasks;

private:

    static bool loadXML(const std::string & fn, Context *ctx/*, bool initAsynch = false*/);

    static bool loadView(const std::string & fn, Context* ctx);

    static bool saveXML(const std::string & fn,const Context* ctx);

    static bool saveView(const std::string & fn,const Context* ctx);

    static void createNodesFromXML(helper::TreeElement::SPtr rootElement, Context *ctx);

    static void createLinksFromXML(helper::TreeElement::SPtr rootElement, Context *ctx);

    static void initializeDataFromXML(helper::TreeElement::SPtr rootElement, Context *ctx);

    static void saveContextToXML(helper::TreeElement::SPtr node,const  Context *ctx);

    static void saveContextViewToXML(helper::TreeElement::SPtr node,const  Context *ctx);

};

}
