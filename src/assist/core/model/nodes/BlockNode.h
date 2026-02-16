#pragma once

#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <cstring>

namespace assist::core {

class BlockNode : public BaseNode, public virtual BaseNodeOwner {
public:
    typedef std::shared_ptr<BlockNode> SPtr;
    typedef std::weak_ptr<BlockNode> WPtr;

    struct BlockInit {

        BlockInit(const std::string & n,BlockNode * b)
        : name(n)
        , block(b)
        {}

        template<class T>
        inline operator T &() const {
            T * res = new T();
            res->setName(name);
            block->m_nodes.push_back(std::shared_ptr<T>(res));
            res->m_owner = block;
            res->finalize();
            return *res;
        }

        std::string name;
        BlockNode * block;
    };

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

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }
        virtual ~BlockInput() {
            destroySentinelle();
        }

        const char * getName() const { return m_name; }

        const char * getHelp() const { return m_input.getHelp(); }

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

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }
        virtual ~BlockOutput() {
            destroySentinelle();
        }

        const char * getName() const { return m_name; }

        const char * getHelp() const { return m_output.getHelp(); }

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

    std::string getPath() const override { return BaseNode::getPath(); }

    BlockInit add_node(const char * name) { return BlockInit(name,this); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const std::vector<std::shared_ptr<core::BaseNode>> & getNodes() { return m_nodes; }

    const std::vector<BlockInput* > & getInputs() { return m_inputs; }

    const std::vector<BlockOutput* > & getOutputs() { return m_outputs; }

    void expose_input(core::BaseDataLinkIn * c, const char* name = "") {
        m_inputs.push_back(new BlockInput(*c,this, name));
    }

    void expose_input(core::BaseDataLinkInOut * c, const char* name = "") {
        m_inputs.push_back(new BlockInput(*c,this, name));
    }

    void expose_input(core::TaskInput_BaseConnectable * c, const char* name = "") {
        m_inputs.push_back(new BlockInput(*c,this, name));
    }

    void expose_input(core::BaseDataSignal * c, const char* name = "") {
        m_inputs.push_back(new BlockInput(*c,this, name));
    }

    void expose_output(core::BaseDataLinkInOut * c, const char* name = "") {
        m_outputs.push_back(new BlockOutput(*c,this, name));
    }

    void expose_output(core::BaseDataLinkOut * c, const char* name = "") {
        m_outputs.push_back(new BlockOutput(*c,this, name));
    }

    void expose_output(core::BaseDataOut * c, const char* name = "") {
        m_outputs.push_back(new BlockOutput(*c,this, name));
    }

    void expose_output(core::BaseSignalOut * c, const char* name = "") {
        m_outputs.push_back(new BlockOutput(*c,this, name));
    }

    void expose_output(core::BaseDataSignal * c, const char* name = "") {
        m_outputs.push_back(new BlockOutput(*c,this, name));
    }

    template<class T>
    class Multiplexor : public core::SimpleTaskNode
                      , public core::TaskInput_OnSignal<T> {
    public:
        SignalOut<T> d_signal_out;

        Multiplexor()
        : core::TaskInput_OnSignal<T>("in","input signal outside")
        , d_signal_out(_init("out","Forward signal")) {}

        void on_signal(T * ev) { d_signal_out.notify(ev); }
    };

private:
    std::vector<std::shared_ptr<core::BaseNode>> m_nodes;
    std::vector<BlockInput* > m_inputs;
    std::vector<BlockOutput* > m_outputs;

//    static void ReleaseDestroyNode(core::BaseNode *) {
//        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
//        //The destruction of the pointer is supposed to be handeled by the component who created it
//        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
//        //until the link is registered to the component it is supoosed to be valid
//        //most of the time the pointer is a class member of this component
//    }
};


}
