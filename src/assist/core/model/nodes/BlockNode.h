#pragma once

#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/DataNode.h>

namespace assist::core {

class BlockNode : public BaseNode {
public:
    typedef std::shared_ptr<BlockNode> SPtr;
    typedef std::weak_ptr<BlockNode> WPtr;


    template<class T>
    T * add_node(const char * name) {
        T * res = new T();
        res->setName(name);
        m_nodes[name] = std::shared_ptr<T>(res);
        res->validate_node();
        return res;
    }

    template<class T>
    core::DataNode<T> * add_data(const char * name) {
        core::DataNode<T> * res = new DataNode<T>();
        res->setName(name);
        m_nodes[name] = std::shared_ptr<core::DataNode<T>>(res);
        res->validate_node();
        return res;
    }

    const std::type_info& getTypeInfo() const { return typeid(*this); }

    const std::map<std::string, std::shared_ptr<core::BaseNode>> & getNodes() { return m_nodes; }

    std::set<core::BaseConnectable*> & getExposedConnectable() { return m_exposed_connectable; }

    void expose_pin(core::BaseConnectable * c) { m_exposed_connectable.insert(c); }


private:
    std::map<std::string, std::shared_ptr<core::BaseNode>> m_nodes;
    std::set<core::BaseConnectable*> m_exposed_connectable;

};


}
