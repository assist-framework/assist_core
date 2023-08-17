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

    void delData(BaseDataNode::SPtr dn) {
        m_data.erase(dn);
    }

    void delTask(TaskNode::SPtr tn) {
        m_tasks.erase(tn);
    }

    void delContext(std::weak_ptr<ContextNode> cn);

    void clear() ;

    bool empty() {
        return !(m_data.size() + m_tasks.size() + m_contexts.size());
    }

    const std::set<BaseDataNode::SPtr> & getDatas() const { return m_data; }

    const std::set<TaskNode::SPtr> & getTasks() const { return m_tasks; }

    const std::set<std::shared_ptr<ContextNode> > & getContexts() const { return m_contexts; }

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

    std::weak_ptr<ContextNode> createContext(BaseObjectDescription* arg);

    virtual InternalDataContainer & internalData() { return m_internalDatas; }

    virtual const InternalDataContainer & internalData() const { return m_internalDatas; }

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

    inline bool loadXML(const std::string & fn, bool initAsynch = false) {
        return loadXML(fn,this,initAsynch);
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
    std::set<std::shared_ptr<ContextNode>> m_contexts;

private:

    static bool loadXML(const std::string & fn, Context *ctx, bool initAsynch = false);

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
