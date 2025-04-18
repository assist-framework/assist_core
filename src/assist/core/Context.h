#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/BackTrace.h>

namespace assist::core {
class ContextNode;

class Context : public InternalDataOwner {
public:

    class ContextModificationCallback {
    public:
        ContextModificationCallback() { getRootContext()->addContextModificationCallback(this); }

        virtual ~ContextModificationCallback() { getRootContext()->delContextModificationCallback(this); }

        virtual void node_created(BaseNode::SPtr obj) = 0;

        virtual void node_delete(BaseNode::SPtr obj) = 0;
    };

	static Context * getRootContext();

    void clear() {
        while (m_nodes.size())
            delNode(*m_nodes.begin());
    }

    bool empty() { return m_nodes.empty(); }

    const std::set<BaseNode::SPtr> & getNodes() const { return m_nodes; }

    const std::set<BaseDataNode::SPtr> & getDatas() const { return m_data->get(); }

    const std::set<TaskNode::SPtr> & getTasks() const { return m_tasks->get(); }

    BaseNode::SPtr createNode(BaseObjectDescription* arg) {
        for(auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
            core::ObjectFactory * factory = it->second;

            BaseNode::SPtr obj = factory->create(arg);
            if (obj != NULL) return obj;
        }

        return NULL;
    }

    BaseNode::WPtr getNode(std::string name) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it)->getName() == name) {
                return (*it);
            }
        }
        return BaseNode::WPtr();
    }

    BaseNode::WPtr getNode(const BaseNode * node) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it).get() == node) {
                return (*it);
            }
        }
        return BaseNode::WPtr();
    }

    BaseDataNode::WPtr getData(std::string name) {
        return m_data->find(name);
    }

    TaskNode::WPtr getTask(std::string name) {
        return m_tasks->find(name);
    }

	const std::type_info& getTypeInfo() const {
        return typeid(Context);
    }

    class FastAccessor {
    public:
        typedef std::shared_ptr<FastAccessor> SPtr;

        virtual void notify_add(core::BaseNode::SPtr n) = 0;

        virtual void notify_del(core::BaseNode::SPtr n) = 0;

    };

    template<class T>
    class TFastAccessor : public FastAccessor {
    public:

        typedef std::shared_ptr<TFastAccessor<T>> SPtr;

        void notify_add(core::BaseNode::SPtr n) override {
            if (auto c = std::dynamic_pointer_cast<T>(n)) {
                m_objects.insert(c);
            }
        }

        void notify_del(core::BaseNode::SPtr n) override {
            if (auto c = std::dynamic_pointer_cast<T>(n)) {
                m_objects.erase(c);
            }
        }

        std::weak_ptr<T> find(std::string name) {
            for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
                if ((*it)->getName() == name) return *it;
            }
            return std::weak_ptr<T>();
        }

        const typename std::set<std::shared_ptr<T> >::const_iterator cbegin() const { return m_objects.cbegin(); }

        const typename std::set<std::shared_ptr<T> >::const_iterator cend() const { return m_objects.cend(); }

        typename std::set<std::shared_ptr<T> >::iterator begin() { return m_objects.begin(); }

        typename std::set<std::shared_ptr<T> >::iterator end() { return m_objects.end(); }

        const std::set<std::shared_ptr<T> > & get() const { return m_objects; }

    private:
        std::set<std::shared_ptr<T> > m_objects;
    };

    template<class T>
    void allocate_fast_access() {
        auto it = m_fast_access.find((&typeid(T)));
        if (it!=m_fast_access.cend()) return;

        FastAccessor::SPtr accessor(new TFastAccessor<T>());

        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            accessor->notify_add(*it);
        }

        m_fast_access[&typeid(T)] = accessor;
    }

    template<class T>
    typename TFastAccessor<T>::SPtr getFastAccess() const {
        auto it = m_fast_access.find((&typeid(T)));
        if (it==m_fast_access.cend()) return typename TFastAccessor<T>::SPtr(new TFastAccessor<T>());
        return std::reinterpret_pointer_cast<TFastAccessor<T>>(it->second);
    }

    void addNode(BaseNode::SPtr n) {
        if (n==NULL) {
            std::cerr << "Cannot add a NULL node" << std::endl;
            return;
        }

//        if (n->getName().empty()) generateName(n);
//        if (! isFreeId(n->getName())) generateName(n);
//        if (n->getName().find(".") != std::string::npos) generateName(n);

        m_nodes.insert(n);

        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
            it->second->notify_add(n);
        }

        for(auto it=m_modification_call_back.cbegin();it!=m_modification_call_back.cend();it++)
            (*it)->node_created(n);
    }

    bool isFreeId(const std::string & id) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it)->getName() == id) return false;
        }

        return true;
    }

    void delNode(BaseNode::SPtr tn) {
        for(auto it=m_modification_call_back.cbegin();it!=m_modification_call_back.cend();it++)
            (*it)->node_delete(tn);

        m_nodes.erase(tn);
        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
            it->second->notify_del(tn);
        }
    }

    void delNode(BaseNode * obj) {
        BaseNode::SPtr tn = findNode(obj);
        if (tn) delNode(tn);
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

    BaseNode::SPtr findNode(BaseNode * n) {
       for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
           if ((*it).get()==n) return *it;
       }
       return NULL;
    }

    void initContext() {
        for (auto it = getNodes().begin(); it != getNodes().end(); ++it) {
            (*it)->init();
        }
    }

private:
    Context()
    : m_internalData(this) {
        allocate_fast_access<BaseDataNode>();
        allocate_fast_access<TaskNode>();

        m_data = getFastAccess<BaseDataNode>();
        m_tasks = getFastAccess<TaskNode>();
    }

    std::set<BaseNode::SPtr> m_nodes;

    TFastAccessor<BaseDataNode>::SPtr m_data;
    TFastAccessor<TaskNode>::SPtr m_tasks;

    std::map<const std::type_info *,FastAccessor::SPtr> m_fast_access;

    std::set<ContextModificationCallback*> m_modification_call_back;

    InternalDataContainer m_internalData;

    void addContextModificationCallback(ContextModificationCallback * l) {
        m_modification_call_back.insert(l);
    }

    void delContextModificationCallback(ContextModificationCallback * l) {
        m_modification_call_back.erase(l);
    }



};

}
