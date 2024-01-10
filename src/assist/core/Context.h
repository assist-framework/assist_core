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

//    void delTask(BaseDataNode * tn) {
//        for (auto it=m_data.begin();it!=m_data.end();it++) {
//            if ((*it).get() == tn) {
//                BaseDataNode::SPtr tmp = (*it);// copy reference to remove the data before deleting it
//                m_data.erase(it);
//                tmp = NULL;
//                return;
//            }
//        }
//    }

    void delData(BaseDataNode::SPtr dn) { delNode(dn); }

//    void delTask(TaskNode * tn) { delNode(tn); }
//        for (auto it=m_tasks.begin();it!=m_tasks.end();it++) {
//            if ((*it).get() == tn) {
//                TaskNode::SPtr tmp = (*it);// copy reference to remove the data before deleting it
//                m_tasks.erase(it);
//                tmp = NULL;
//                return;
//            }
//        }
//    }

    void delTask(TaskNode::SPtr tn) { delNode(tn); }

    void clear() ;

    bool empty() { return m_nodes.empty(); }

    const std::set<BaseNode::SPtr> & getNodes() const { return m_nodes; }

    const std::set<BaseDataNode::SPtr> & getDatas() const { return m_data->get(); }

    const std::set<TaskNode::SPtr> & getTasks() const { return m_tasks->get(); }

    BaseDataNode::WPtr createData(BaseObjectDescription* arg) {
        for(auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
            core::ObjectFactory * factory = it->second;
            if (!factory->hasData()) continue;

            BaseNode::SPtr obj = factory->create(arg);
            if (BaseDataNode::SPtr data = std::dynamic_pointer_cast<BaseDataNode>(obj)) {
                addNode(data);
                return data;
            }
        }

        return BaseDataNode::WPtr();
    }

    void addTask(TaskNode::SPtr t) { addNode(t); }

    TaskNode::WPtr createTask(BaseObjectDescription* arg) {
        for(auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
            core::ObjectFactory * factory = it->second;
            if (!factory->hasTask()) continue;

            BaseNode::SPtr obj = factory->create(arg);
            if (TaskNode::SPtr task = std::dynamic_pointer_cast<TaskNode>(obj)) {
                addNode(task);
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
            addNode(obj);
            return obj;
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
        return m_data->find(id);
    }

    BaseDataNode::WPtr getData(std::string name) {
        return m_data->find(name);
    }

    TaskNode::WPtr getTask(size_t id) {
        return m_tasks->find(id);
    }

    TaskNode::WPtr getTask(std::string name) {
        return m_tasks->find(name);
    }

	const std::type_info& getTypeInfo() const {
        return typeid(Context);
    }

    inline bool loadXML(const std::string & fn/*, bool initAsynch = false*/) {
        return loadXML(fn,this/*,initAsynch*/);
    }

//    inline bool loadView(const std::string & fn) {
//        return loadView(fn,this);
//    }

    inline bool saveXML(const std::string & fn) {
        return saveXML(fn,this);
    }

//    inline bool saveView(const std::string & fn) {
//        return saveView(fn,this);
//    }

    class FastAccessor {
    public:
        typedef std::shared_ptr<FastAccessor> SPtr;

        virtual void add(core::BaseNode::SPtr n) = 0;

        virtual void del(core::BaseNode::SPtr n) = 0;

    };

    template<class T>
    class TFastAccessor : public FastAccessor {
    public:

        typedef std::shared_ptr<TFastAccessor<T>> SPtr;

        void add(core::BaseNode::SPtr n) override {
            if (auto c = std::dynamic_pointer_cast<T>(n)) {
                m_objects.insert(c);
            }
        }

        void del(core::BaseNode::SPtr n) override {
            if (auto c = std::dynamic_pointer_cast<T>(n)) {
                m_objects.erase(c);
            }
        }

        std::weak_ptr<T> find(size_t id) {
            for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
                if ((*it)->getId() == id) return *it;
            }
            return std::weak_ptr<T>();
        }

        std::weak_ptr<T> find(std::string name) {
            for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
                if ((*it)->getName() == name) return *it;
            }
            return std::weak_ptr<T>();
        }

        const std::set<std::shared_ptr<T> > & get() const { return m_objects; }

    private:
        std::set<std::shared_ptr<T> > m_objects;
    };

    template<class T>
    void allocate_fast_access() {
        auto it = m_fast_access.find((&typeid(T)));
        if (it!=m_fast_access.cend()) return;

        FastAccessor::SPtr accessor(new TFastAccessor<T>());

        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++)
            accessor->add(*it);

        m_fast_access[&typeid(T)] = accessor;
    }

    template<class T>
    typename TFastAccessor<T>::SPtr getFastAccess() const {
        auto it = m_fast_access.find((&typeid(T)));
        if (it==m_fast_access.cend()) return typename TFastAccessor<T>::SPtr(new TFastAccessor<T>());
        return std::reinterpret_pointer_cast<TFastAccessor<T>>(it->second);
    }

protected:
    Context()
    : m_internalDatas(this) {
        allocate_fast_access<BaseDataNode>();
        allocate_fast_access<TaskNode>();

        m_data = getFastAccess<BaseDataNode>();
        m_tasks = getFastAccess<TaskNode>();
    }

	InternalDataContainer m_internalDatas;

    void addNode(BaseNode::SPtr n) {
        if (n==NULL) return;
        m_nodes.insert(n);

        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++)
            it->second->add(n);
    }

    void delNode(BaseNode::SPtr tn) {
        BaseNode::SPtr tmp = tn;// copy reference to remove the data before deleting it
        m_nodes.erase(tn);
        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++)
            it->second->del(tn);
        tmp = NULL;
    }

private:
    std::set<BaseNode::SPtr> m_nodes;
    TFastAccessor<BaseDataNode>::SPtr m_data;
    TFastAccessor<TaskNode>::SPtr m_tasks;
//    std::set<BaseDataNode::SPtr > m_data;
//    std::set<TaskNode::SPtr > m_tasks;

    std::map<const std::type_info *,FastAccessor::SPtr> m_fast_access;
private:

    static bool loadXML(const std::string & fn, Context *ctx/*, bool initAsynch = false*/);

//    static bool loadView(const std::string & fn, Context* ctx);

    static bool saveXML(const std::string & fn,const Context* ctx);

//    static bool saveView(const std::string & fn,const Context* ctx);

    static void createNodesFromXML(helper::TreeElement::SPtr rootElement, Context *ctx);

    static void createLinksFromXML(helper::TreeElement::SPtr rootElement, Context *ctx);

    static void initializeDataFromXML(helper::TreeElement::SPtr rootElement, Context *ctx);

    static void saveContextToXML(helper::TreeElement::SPtr node,const  Context *ctx);

//    static void saveContextViewToXML(helper::TreeElement::SPtr node,const  Context *ctx);

};

}
