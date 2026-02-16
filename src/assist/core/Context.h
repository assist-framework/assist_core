#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <string>
#include <vector>

namespace assist::core {
class ContextNode;

class Context : public InternalDataOwner {
    friend class Allocator;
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

    const std::vector<BaseNode::SPtr> & getNodes() const { return m_nodes; }

    const std::vector<BaseDataNode::SPtr> & getDatas() const { return m_data->get(); }

    const std::vector<TaskNode::SPtr> & getTasks() const { return m_tasks->get(); }

    BaseNode::SPtr getNode(std::string name) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it)->getName() == name) {
                return (*it);
            }
        }
        return NULL;
    }

    BaseNode::SPtr getNode(BaseNode * node) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it).get() == node) {
                return (*it);
            }
        }
        return NULL;
    }

    BaseDataNode::WPtr getData(std::string name) {
        return m_data->find(name);
    }

    TaskNode::WPtr getTask(std::string name) {
        return m_tasks->find(name);
    }

    const std::type_info& getTypeInfo() const override {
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

        virtual ~TFastAccessor(){}

        typedef std::shared_ptr<TFastAccessor<T>> SPtr;

        void notify_add(core::BaseNode::SPtr n) override {
            if (auto c = std::dynamic_pointer_cast<T>(n)) {
                m_objects.push_back(c);
            }
        }

        void notify_del(core::BaseNode::SPtr n) override {
            if (auto c = std::dynamic_pointer_cast<T>(n)) {
                m_objects.erase(std::remove(m_objects.begin(), m_objects.end(), c), m_objects.end());
            }
        }

        std::weak_ptr<T> find(std::string name) {
            for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
                if ((*it)->getName() == name) return *it;
            }
            return std::weak_ptr<T>();
        }

        const typename std::vector<std::shared_ptr<T> >::const_iterator cbegin() const { return m_objects.cbegin(); }

        const typename std::vector<std::shared_ptr<T> >::const_iterator cend() const { return m_objects.cend(); }

        typename std::vector<std::shared_ptr<T> >::iterator begin() { return m_objects.begin(); }

        typename std::vector<std::shared_ptr<T> >::iterator end() { return m_objects.end(); }

        const std::vector<std::shared_ptr<T> > & get() const { return m_objects; }

    private:
        std::vector<std::shared_ptr<T> > m_objects;
    };

    template<class T>
    typename TFastAccessor<T>::SPtr getFastAccess() {
        auto it = m_fast_access.find((&typeid(T)));
        if (it==m_fast_access.cend()) {
            typename TFastAccessor<T>::SPtr res(new TFastAccessor<T>());
            for (unsigned i=0;i<m_nodes.size();i++) res->notify_add(m_nodes[i]);
            m_fast_access[&typeid(T)] = res;
            return res;
        } else {
            return std::reinterpret_pointer_cast<TFastAccessor<T>>(it->second);
        }
    }

    void addNode(BaseNode::SPtr n) {
        if (n==NULL) {
            std::cerr << "Cannot add a NULL node" << std::endl;
            return;
        }

//        if (n->getName().empty()) generateName(n);
//        if (! isFreeId(n->getName())) generateName(n);
//        if (n->getName().find(".") != std::string::npos) generateName(n);

        n->d_name.beginEdit().update(generateUniqueName(n->getClassName()));
        n->d_name.endEdit();

        m_nodes.push_back(n);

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

        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
            it->second->notify_del(tn);
        }

        m_nodes.erase(std::remove(m_nodes.begin(), m_nodes.end(), tn), m_nodes.end());
//        m_nodes.erase(tn);
    }

    void delNode(BaseNode * obj) {
        BaseNode::SPtr tn = getNode(obj);
        if (tn) delNode(tn);
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

    void initContext() {
        for (auto it = getNodes().begin(); it != getNodes().end(); ++it) {
            (*it)->init();
        }
    }

    static std::string generateUniqueName(const std::string & className);

    const std::unordered_map<const Allocator* ,std::map<const Allocator*,std::function<void()>>> & getAllocatorMap() { return m_allocator_map; }

private:
    Context()
    : m_internalData(this) {
        m_data = getFastAccess<BaseDataNode>();
        m_tasks = getFastAccess<TaskNode>();
    }

    virtual ~Context(){}

    std::vector<BaseNode::SPtr> m_nodes;
    TFastAccessor<BaseDataNode>::SPtr m_data;
    TFastAccessor<TaskNode>::SPtr m_tasks;

    std::unordered_map<const std::type_info *,FastAccessor::SPtr> m_fast_access;
    std::unordered_set<ContextModificationCallback*> m_modification_call_back;

    std::unordered_map<const Allocator* ,std::map<const Allocator*,std::function<void()>>> m_allocator_map;

    InternalDataContainer m_internalData;

    void addContextModificationCallback(ContextModificationCallback * l) {
        m_modification_call_back.insert(l);
    }

    void delContextModificationCallback(ContextModificationCallback * l) {
        m_modification_call_back.erase(l);
    }
};

}
