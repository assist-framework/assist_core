#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/model/GroupNode.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/BackTrace.h>

namespace assist::core {
class ContextNode;

class Context : public InternalDataOwner {
public:

    class SaveLoadCallback {
    public:
        SaveLoadCallback() { getRootContext()->addSaveLoadCallback(this); }

        virtual ~SaveLoadCallback() { getRootContext()->delSaveLoadCallback(this); }

        virtual void callback_load(const std::string & filename) = 0;

        virtual void callback_save(const std::string & filename) = 0;
    };

    class ContextModificationCallback {
    public:
        ContextModificationCallback() { getRootContext()->addContextModificationCallback(this); }

        virtual ~ContextModificationCallback() { getRootContext()->delContextModificationCallback(this); }

        virtual void node_created(BaseNode::SPtr obj, size_t id) = 0;

        virtual void node_delete(BaseNode::SPtr obj) = 0;

        virtual void node_id_changed(BaseNode::SPtr obj,size_t id,size_t prev_id) = 0;
    };

	static Context * getRootContext();


//    void delObject(BaseNode * obj) { delNode(getId(obj)); }

//    void delObject(BaseNode::SPtr obj) { delNode(getId(obj)); }

//    void delData(BaseDataNode::SPtr dn) { delNode(getId(dynamic_cast<BaseNode*>(dn.get()))); }

//    void delTask(TaskNode::SPtr tn) { delNode(getId(dynamic_cast<BaseNode*>(tn.get()))); }

    void clear() {
        while (m_nodes.size())
            delNode(m_nodes.begin()->first);
    }

    bool empty() { return m_nodes.empty(); }

    const std::map<size_t,BaseNode::SPtr> & getNodes() const { return m_nodes; }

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
            if (it->second->getName() == name) {
                return it->second;
            }
        }
        return BaseNode::WPtr();
    }

    BaseNode::WPtr getNode(const BaseNode * node) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if (it->second.get() == node) {
                return it->second;
            }
        }
        return BaseNode::WPtr();
    }

    BaseNode::WPtr getNode(size_t id) {
        auto it = m_nodes.find(id);
        if (it == m_nodes.cend()) return BaseNode::WPtr();
        return it->second;
    }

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

    inline bool loadXML(const std::string & fn) {
        if (! doLoadXML(fn)) return false;

        for (auto it=m_callback_saveload.cbegin();it!=m_callback_saveload.cend();it++)
            (*it)->callback_load(fn);

        return true;
    }

    inline bool saveXML(const std::string & fn) {
        if (! doSaveXML(fn)) return false;

        for (auto it=m_callback_saveload.cbegin();it!=m_callback_saveload.cend();it++)
            (*it)->callback_save(fn);

        return true;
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
            accessor->notify_add(it->second);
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

        auto it = m_nodes.find(n->getId());
        if (it != m_nodes.cend()) {
            std::cerr << "Error id " << n->getId() << " already exists" << std::endl;
            assist::core::helper::BackTrace::dump();
            return;
        }

        m_nodes[n->getId()] = n;

        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
            it->second->notify_add(n);
        }

        for(auto it=m_modification_call_back.cbegin();it!=m_modification_call_back.cend();it++)
            (*it)->node_created(n,n->getId());
    }

    void delNode(BaseNode::SPtr tn) { delNode(getId(tn)); }

    size_t getId(BaseNode::SPtr tn) { return getId(tn.get()); }

    void setId(const BaseNode::SPtr tn, size_t id) {
        if (tn == NULL) {
            std::cerr << "Cannot set id of a NULL node" << std::endl;
            assist::core::helper::BackTrace::dump();
            return;
        }
        if (id == 0) {
            std::cerr << "Cannot set id to 0 " << std::endl;
            assist::core::helper::BackTrace::dump();
            return;
        }
        auto it = m_nodes.find(id);
        if (it != m_nodes.cend()) {
            if (it->second  == tn) return;

            std::cerr << "Error cannot move id of " << tn->getName() << " to id " << id << " since " << it->second->getName() << " has already this id" << std::endl;
            assist::core::helper::BackTrace::dump();
            return;
        }

        size_t prev_id = getId(tn);

        m_nodes[id] = tn;
        tn->m_id = id;

        if (prev_id != 0) m_nodes.erase(prev_id);

        for(auto it=m_modification_call_back.cbegin();it!=m_modification_call_back.cend();it++)
            (*it)->node_id_changed(tn,id,prev_id);
    }

    void setId(const BaseNode * tn, size_t id) {
        setId(getNode(tn).lock(),id);
    }

    bool isFreeId(size_t id) {
        auto it = m_nodes.find(id);
        return it == m_nodes.cend();
    }

    size_t getId(const BaseNode * tn) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if (it->second.get() == tn) {
                return it->first;
            }
        }
        return 0;
    }

    void delNode(BaseNode * obj) { delNode(getId(obj)); }

    void delNode(size_t id) {
        if (id == 0) return;

        auto it=m_nodes.find(id);
        if (it == m_nodes.cend()) return;

        BaseNode::SPtr tn = it->second;
        for(auto it=m_modification_call_back.cbegin();it!=m_modification_call_back.cend();it++)
            (*it)->node_delete(tn);

        m_nodes.erase(id);
        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
            it->second->notify_del(tn);
        }
    }

    GroupNode::SPtr getGroup(size_t id) {
        for (auto it=m_groups->cbegin();it!=m_groups->cend();it++) {
            if ((*it)->getId()==id) {
                return *it;
            }
        }
        return NULL;
    }

    const std::set<GroupNode::SPtr> & getGroups() const {
        return m_groups->get();
    }

    GroupNode::SPtr createGroup() {
        GroupNode::SPtr res(new GroupNode());
        return res;
    }

    std::set<core::BaseNode::SPtr> getGroupedNodes(size_t id) const{
        std::set<core::BaseNode::SPtr> res;
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if (it->second->getGroupId() == id) {
                res.insert(it->second);
            }
        }
        return res;
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

    void load_treeElement(helper::TreeElement::SPtr e, size_t g,std::vector<ConnectionLoading::SPtr> & connections);

private:
    Context()
    : m_internalData(this) {
        allocate_fast_access<BaseDataNode>();
        allocate_fast_access<TaskNode>();
        allocate_fast_access<GroupNode>();

        m_data = getFastAccess<BaseDataNode>();
        m_tasks = getFastAccess<TaskNode>();
        m_groups = getFastAccess<GroupNode>();
    }

    std::map<size_t,BaseNode::SPtr> m_nodes;
//    std::set<GroupNode::SPtr> m_groups;

    TFastAccessor<BaseDataNode>::SPtr m_data;
    TFastAccessor<TaskNode>::SPtr m_tasks;
    TFastAccessor<GroupNode>::SPtr m_groups;

    std::map<const std::type_info *,FastAccessor::SPtr> m_fast_access;

    std::set<SaveLoadCallback *> m_callback_saveload;
    std::set<ContextModificationCallback*> m_modification_call_back;

    void addSaveLoadCallback(SaveLoadCallback * l) {
        m_callback_saveload.insert(l);
    }

    void delSaveLoadCallback(SaveLoadCallback * l) {
        m_callback_saveload.erase(l);
    }

    void addContextModificationCallback(ContextModificationCallback * l) {
        m_modification_call_back.insert(l);
    }

    void delContextModificationCallback(ContextModificationCallback * l) {
        m_modification_call_back.erase(l);
    }


private:
    InternalDataContainer m_internalData;

    bool doLoadXML(const std::string & fn);

    bool doSaveXML(const std::string & fn);

    void load_data(helper::TreeElement::SPtr e, size_t g, std::vector<ConnectionLoading::SPtr> & connections);

    void load_task(helper::TreeElement::SPtr e, size_t g, std::vector<ConnectionLoading::SPtr> & connections);

    void load_group(helper::TreeElement::SPtr rootElement, size_t g, std::vector<ConnectionLoading::SPtr> & connections);

    void createNodesFromXML(helper::TreeElement::SPtr rootElement);

//    void createLinksFromXML(helper::TreeElement::SPtr rootElement);

    void initializeDataFromXML(helper::TreeElement::SPtr rootElement);

//    void saveContextToXML(helper::TreeElement::SPtr node);

};

}
