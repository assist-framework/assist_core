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

class RootContext : public InternalDataOwner, public ContainerContext {
    friend class Allocator;
public:

    class ContextModificationCallback {
    public:
        ContextModificationCallback() { getRootContext()->addContextModificationCallback(this); }

        virtual ~ContextModificationCallback() { getRootContext()->delContextModificationCallback(this); }

        virtual void node_created(BaseNode * obj) = 0;

        virtual void node_delete(BaseNode * obj) = 0;
    };

    static RootContext * getRootContext();

    bool empty() { return m_nodes.empty(); }

    void initContext() {
        for (auto n : getNodes()) {
            n->init();
        }
    }

    const std::unordered_map<const Allocator* ,std::unordered_map<Base*,std::function<void()>>> & getAllocatorMap() { return m_allocator_map; }

    void notify_add(BaseNode * n) const {
        for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
            it->second->notify_add(n);
        }

        for(auto it=m_modification_call_back.cbegin();it!=m_modification_call_back.cend();it++)
            (*it)->node_created(n);
    }

    void notify_del(BaseNode * tn) const {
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
            n->setContainerContext(NULL);
        }
    }

    BaseNode * getNode(std::string name) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it)->getName() == name) {
                return (*it).get();
            }
        }
        return NULL;
    }

    bool nameExists(const std::string & id) const override {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it)->getName() == id) return true;
        }

        return false;
    }

    void storeNodeSPtr(std::shared_ptr<BaseNode> n) override {
        if (!n) return;

        const std::string currentName = n->getName();
        n->d_name.beginEdit().update(makeUniqueName(currentName.empty() ? n->getClassName() : currentName));
        n->d_name.endEdit();

        m_nodes.push_back(n);

        notify_add(n.get());
    }

    void delNodeSPtr(std::shared_ptr<BaseNode> tn) override {
        tn->m_context = NULL; // disable tasks
        m_nodes.erase(std::remove(m_nodes.begin(), m_nodes.end(), tn), m_nodes.end());
        notify_del(tn.get());
    }

    const std::vector<std::shared_ptr<BaseNode> > & getNodesSptr() const { return m_nodes; }

    std::shared_ptr<BaseNode> findNodeSptr(const BaseNode * node) const override {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it).get() == node) {
                return (*it);
            }
        }
        return NULL;
    }

    Iterable<BaseNode> getNodes() const override { return makeContainerIterable<BaseNode>(m_nodes); }

    ContainerContext * getParent() const override { return NULL; }

    Iterable<Connection> getAllConnections() const {
        auto res = core::makeMultiIterable<Connection>();
        for (auto* n : getNodes()) {
            res.add(n->getConnections()); // should search recursively in child of groups and blocs
        }
        return res;
    }

private:
    RootContext() {
        m_data = getFastAccess<BaseDataNode>();
        m_tasks = getFastAccess<TaskNode>();
        m_groups = getFastAccess<GroupNode>();
    }

    ~RootContext() override{}

    std::vector<std::shared_ptr<BaseNode> > m_nodes;
    TFastAccessor<BaseDataNode>::SPtr m_data;
    TFastAccessor<TaskNode>::SPtr m_tasks;
    TFastAccessor<GroupNode>::SPtr m_groups;
    std::unordered_set<ContextModificationCallback*> m_modification_call_back;

    std::unordered_map<const Allocator* ,std::unordered_map<Base*,std::function<void()>>> m_allocator_map;

    void addContextModificationCallback(ContextModificationCallback * l) {
        m_modification_call_back.insert(l);
    }

    void delContextModificationCallback(ContextModificationCallback * l) {
        m_modification_call_back.erase(l);
    }


    void concat_child_nodes(MultiIterableBuilder<BaseNode> & builder,core::ContainerContext * c) {
        builder.add(c->getNodes());
        for (auto n : c->getNodes()) {
            if (auto child_ctx = dynamic_cast<core::ContainerContext *>(n)) {
                concat_child_nodes(builder,child_ctx);
            }
        }
    }
};


}
