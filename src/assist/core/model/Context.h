#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/GroupNode.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <string>
#include <vector>

namespace assist::core {
class ContextNode;

class Context : public InternalDataOwner, public BaseNodeOwner {
    friend class Allocator;
public:

    class ContextModificationCallback {
    public:
        ContextModificationCallback() { getRootContext()->addContextModificationCallback(this); }

        virtual ~ContextModificationCallback() { getRootContext()->delContextModificationCallback(this); }

        virtual void node_created(BaseNode * obj) = 0;

        virtual void node_delete(BaseNode * obj) = 0;
    };

	static Context * getRootContext();

    std::string getPath(const std::string & c) const override { return c; }

    bool empty() { return m_nodes.empty(); }

    // const std::vector<BaseDataNode::SPtr> & getDatas() const { return m_data->get(); }

    // const std::vector<TaskNode::SPtr> & getTasks() const { return m_tasks->get(); }

    // BaseDataNode::WPtr getData(std::string name) { return m_data->find(name); }

    // TaskNode::WPtr getTask(std::string name) { return m_tasks->find(name); }

    const std::type_info& getTypeInfo() const override { return typeid(Context); }

    class FastAccessor {
    public:
        typedef std::shared_ptr<FastAccessor> SPtr;

        virtual void notify_add(BaseNode * n) = 0;

        virtual void notify_del(BaseNode * n) = 0;

    };

    template<class T>
    class TFastAccessor : public FastAccessor {
    public:

        virtual ~TFastAccessor(){}

        typedef std::shared_ptr<TFastAccessor<T>> SPtr;

        void notify_add(BaseNode * n) override {
            if (auto c = dynamic_cast<T*>(n)) {
                m_objects.push_back(c);
            }
        }

        void notify_del(BaseNode * n) override {
            if (auto c = dynamic_cast<T*>(n)) {
                m_objects.erase(std::remove(m_objects.begin(), m_objects.end(), c), m_objects.end());
            }
        }

        T * find(std::string name) {
            for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
                if ((*it)->getName() == name) return *it;
            }
            return NULL;
        }

        auto begin() { return m_objects.begin(); }
        auto end()   { return m_objects.end(); }

        auto begin() const { return m_objects.begin(); }
        auto end()   const { return m_objects.end(); }

        auto cbegin() const { return m_objects.cbegin(); }
        auto cend()   const { return m_objects.cend(); }

        const std::vector<T*>& get() const { return m_objects; }

    private:
        std::vector<T*> m_objects;
    };

    template<class T>
    typename TFastAccessor<T>::SPtr getFastAccess() {
        auto it = m_fast_access.find((&typeid(T)));
        if (it==m_fast_access.cend()) {
            typename TFastAccessor<T>::SPtr res(new TFastAccessor<T>());
            for (unsigned i=0;i<m_nodes.size();i++) res->notify_add(m_nodes[i].get());
            m_fast_access[&typeid(T)] = res;
            return res;
        } else {
            return std::reinterpret_pointer_cast<TFastAccessor<T>>(it->second);
        }
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

    void initContext() {
        for (auto it = getNodes().begin(); it != getNodes().end(); ++it) {
            (*it)->init();
        }
    }

    const std::unordered_map<const Allocator* ,std::map<const Allocator*,std::function<void()>>> & getAllocatorMap() { return m_allocator_map; }

    void notify_add(BaseNode * n) const override {
        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
            it->second->notify_add(n);
        }

        for(auto it=m_modification_call_back.cbegin();it!=m_modification_call_back.cend();it++)
            (*it)->node_created(n);
    }

    void notify_del(BaseNode * tn) const override {
        for(auto it=m_modification_call_back.cbegin();it!=m_modification_call_back.cend();it++)
            (*it)->node_delete(tn);

        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
            it->second->notify_del(tn);
        }
    }

    const char * getName() const override {
        return "";
    }

    TFastAccessor<BaseDataNode> & getDatas() const { return *m_data.get(); }

    TFastAccessor<TaskNode> & getTasks() const { return *m_tasks.get(); }

    TFastAccessor<GroupNode> & getGroups() const { return *m_groups.get(); }

    // const std::vector<TaskNode::SPtr> & getTasks() const { return m_tasks->get(); }

    BaseDataNode * getData(std::string name) {
        return m_data->find(name);
    }

    TaskNode * getTask(std::string name) { return m_tasks->find(name); }

    void clear() {
        while (m_nodes.size()) {
            std::shared_ptr<BaseNode> n = *m_nodes.begin();
            n->setOwner(NULL);
        }
    }

private:
    Context()
    : m_internalData(this) {
        m_data = getFastAccess<BaseDataNode>();
        m_tasks = getFastAccess<TaskNode>();
        m_groups = getFastAccess<GroupNode>();
    }

    virtual ~Context(){}

    TFastAccessor<BaseDataNode>::SPtr m_data;
    TFastAccessor<TaskNode>::SPtr m_tasks;
    TFastAccessor<GroupNode>::SPtr m_groups;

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
