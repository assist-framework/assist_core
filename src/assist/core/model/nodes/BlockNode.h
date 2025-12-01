#pragma once

#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/DataNode.h>

namespace assist::core {

class BlockNode : public BaseNode {
public:
    typedef std::shared_ptr<BlockNode> SPtr;
    typedef std::weak_ptr<BlockNode> WPtr;

    // class BlockInput : public core::BaseConnectable {
    // public:

    //     BlockInput(core::BaseConnectable * c)
    //     : m_input(c) {}

    //     const char * getName() const {
    //         return m_input->getName();
    //     }

    //     const char * getHelp() const {
    //         return m_input->getHelp();
    //     }

    //     Allocator * allocator() {
    //         return m_input->allocator();
    //     }

    // private:
    //     core::BaseConnectable m_input;
    // };

    inline void add_node(const char * name, core::BaseNode & n) {
        n.setName(name);
        m_nodes[name] = std::shared_ptr<core::BaseNode>(&n,ReleaseDestroy);
        n.validate_node();
    }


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

    static void ReleaseDestroy(core::BaseNode *) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
    }
};


}
