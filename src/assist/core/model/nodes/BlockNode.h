#pragma once

#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/DataNode.h>

namespace assist::core {

class BlockNode : public BaseNode {
public:
    typedef std::shared_ptr<BlockNode> SPtr;
    typedef std::weak_ptr<BlockNode> WPtr;

    class BlockInput : public core::BaseConnectable {
    public:

        BlockInput(core::BaseConnectable & c,BlockNode * owner)
        : m_owner(owner)
        , m_input(c)
        , m_internalData(this) {
            owner->m_inputs.push_back(this);
        }

        const char * getName() const { return m_input.getName(); }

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
    };

    class BlockOutput : public core::BaseConnectable {
    public:

        BlockOutput(core::BaseConnectable & c,BlockNode * owner)
        : m_owner(owner)
        , m_output(c)
        , m_internalData(this) {
            owner->m_outputs.push_back(this);
        }

        const char * getName() const { return m_output.getName(); }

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
    };

    inline void add_node(const char * name, core::BaseNode & n) {
        n.setName(name);
        m_nodes[name] = std::shared_ptr<core::BaseNode>(&n,ReleaseDestroyNode);
        n.validate_node();
    }


    template<class T>
    T & add_node(const char * name) {
        T * res = new T();
        res->setName(name);
        m_nodes[name] = std::shared_ptr<T>(res);
        res->validate_node();
        return *res;
    }

    template<class T>
    core::DataNode<T> & add_data(const char * name) {
        core::DataNode<T> * res = new DataNode<T>();
        res->setName(name);
        m_nodes[name] = std::shared_ptr<core::DataNode<T>>(res);
        res->validate_node();
        return *res;
    }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const std::map<std::string, std::shared_ptr<core::BaseNode>> & getNodes() { return m_nodes; }

    const std::vector<BlockInput* > & getInputs() { return m_inputs; }

    const std::vector<BlockOutput* > & getOutputs() { return m_outputs; }

    void expose_input(core::BaseConnectable * c) {
        m_inputs_dynamic.push_back(std::shared_ptr<BlockInput>(new BlockInput(*c,this)));
    }

    void expose_output(core::BaseConnectable * c) {
        m_output_dynamic.push_back(std::shared_ptr<BlockOutput>(new BlockOutput(*c,this)));
    }

    core::BaseConnectable * getConnectable(const std::string & /*name*/) override {
        std::cerr << "BlockNode getConnectable to do" << std::endl;
        return NULL;
    }

private:
    std::map<std::string, std::shared_ptr<core::BaseNode>> m_nodes;
    std::vector<BlockInput* > m_inputs;
    std::vector<BlockOutput* > m_outputs;


    std::vector<std::shared_ptr<BlockInput> > m_inputs_dynamic;
    std::vector<std::shared_ptr<BlockOutput> > m_output_dynamic;

    static void ReleaseDestroyNode(core::BaseNode *) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
    }

    static void ReleaseDestroyInput(BlockInput *) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
    }

};


}
