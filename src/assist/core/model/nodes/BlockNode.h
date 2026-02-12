#pragma once

#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/DataNode.h>

#include <cstring>

namespace assist::core {

class BlockNode : public BaseNode {
public:
    typedef std::shared_ptr<BlockNode> SPtr;
    typedef std::weak_ptr<BlockNode> WPtr;

    class BlockInput : public core::BaseConnectable {
    public:

        BlockInput(core::BaseConnectable & c,BlockNode * owner, const char* name)
        : m_owner(owner)
        , m_input(c)
        , m_internalData(this)
        {
            if(strlen(name) == 0)
                m_name = m_input.getName();
            else
                m_name = name;
        }

        const char * getName() const { return m_name; }

        const char * getHelp() const { return m_input.getHelp(); }

        Allocator * allocator() { return m_input.allocator(); }

        const std::type_info& getTypeInfo() const { return typeid(*this); }

        InternalDataContainer & internalData() { return m_internalData; }

        const std::string getOwnerPath() const { return m_owner->getName(); }

        inline core::BaseConnectable * getInput() { return &m_input; }

    private:
        BlockNode * m_owner;
        core::BaseConnectable & m_input;
        InternalDataContainer m_internalData;
        const char* m_name;
    };

    class BlockOutput : public core::BaseConnectable {
    public:

        BlockOutput(core::BaseConnectable & c,BlockNode * owner, const char* name)
        : m_owner(owner)
        , m_output(c)
        , m_internalData(this)
        {
            if(strlen(name) == 0)
                m_name = m_output.getName();
            else
                m_name = name;
        }

        const char * getName() const { return m_name; }

        const char * getHelp() const { return m_output.getHelp(); }

        Allocator * allocator() { return m_output.allocator(); }

        const std::type_info& getTypeInfo() const { return typeid(*this); }

        InternalDataContainer & internalData() { return m_internalData; }

        const std::string getOwnerPath() const { return m_owner->getName(); }

        inline core::BaseConnectable * getOutput() { return &m_output; }

    private:
        BlockNode * m_owner;
        core::BaseConnectable & m_output;
        InternalDataContainer m_internalData;
        const char * m_name;
    };

//    inline void add_node(const char * name, core::BaseNode & n) {
//        n.setName(name);
//        m_nodes[name] = std::shared_ptr<core::BaseNode>(&n,ReleaseDestroyNode);
//        n.finalize();
//    }

    struct BlockInit {

        BlockInit(const std::string & n,BlockNode * b)
        : name(n)
        , block(b)
        {}

        template<class T>
        inline operator T &() const {
            T * res = new T();
            res->setName(name);
            block->m_nodes[name] = std::shared_ptr<T>(res);
            res->finalize();
            return *res;
        }

        std::string name;
        BlockNode * block;
    };

    BlockInit add_node(const char * name) {
        return BlockInit(name,this);
    }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const std::map<std::string, std::shared_ptr<core::BaseNode>> & getNodes() { return m_nodes; }

    const std::vector<BlockInput* > & getInputs() { return m_inputs; }

    const std::vector<BlockOutput* > & getOutputs() { return m_outputs; }

    void expose_input(core::BaseConnectable * c, const char* name = "") {
        m_inputs.push_back(new BlockInput(*c,this, name));
    }

    void expose_output(core::BaseConnectable * c, const char* name = "") {
        m_outputs.push_back(new BlockOutput(*c,this, name));
    }

private:
    std::map<std::string, std::shared_ptr<core::BaseNode>> m_nodes;
    std::vector<BlockInput* > m_inputs;
    std::vector<BlockOutput* > m_outputs;

    static void ReleaseDestroyNode(core::BaseNode *) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
    }
};


}
