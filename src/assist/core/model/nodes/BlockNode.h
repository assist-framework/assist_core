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

    // template<class T>
    // class Multiplexor : public core::SimpleTaskNode
    //                   , public core::TaskInput_OnSignal<T> {
    // public:
    //     SignalOut<T> d_signal_out;

    //     Multiplexor()
    //     : core::TaskInput_OnSignal<T>("in","input signal outside")
    //     , d_signal_out(_init("out","Forward signal")) {}

    //     void on_signal(T * ev) { d_signal_out.notify(ev); }
    // };

    template<class T1,class T2>
    inline bool connect(T1 * a,T2 * b) {
        return BaseConnectable::connect(a,b);
    }

    class BaseLinkInputMultiplexor {
    public:
        BaseLinkInputMultiplexor(const std::string & name)
        : m_name(name) {}
        virtual bool canConnect(BaseDataSignal * s) const = 0;
        virtual void connect(BaseDataSignal * s) const = 0;
        virtual void disconnect(BaseDataSignal * s) const = 0;
        const std::string & getName() { return m_name; }
    private:
        std::string m_name;
    };

    class BaseLinkOutputMultiplexor {
    public:
        BaseLinkOutputMultiplexor(const std::string & name)
        : m_name(name) {}
        virtual bool canConnect(BaseDataSignal * s) const = 0;
        virtual void connect(BaseDataSignal * s) const = 0;
        virtual void disconnect(BaseDataSignal * s) const = 0;
        const std::string & getName() { return m_name; }
    private:
        std::string m_name;
    };

    class BaseSignalInputMultiplexor {
    public:
        BaseSignalInputMultiplexor(const std::string & name)
        : m_name(name) {}

        virtual bool canConnect(BaseSignal * s) const = 0;
        virtual void connect(BaseSignal * s) const = 0;
        virtual void disconnect(BaseSignal * s) const = 0;
        const std::string & getName() { return m_name; }
    private:
        std::string m_name;
    };

    class BaseSignalOutputMultiplexor {
    public:
        BaseSignalOutputMultiplexor(const std::string & name)
        : m_name(name) {}

        virtual bool canConnect(TaskInput_BaseConnectable * s) const = 0;
        virtual void connect(TaskInput_BaseConnectable * s) const = 0;
        virtual void disconnect(TaskInput_BaseConnectable * s) const = 0;
        const std::string & getName() { return m_name; }
    private:
        std::string m_name;
    };


    template<class T>
    class LinkInputMultiplexor : public BaseLinkInputMultiplexor {
    public:
        using LinkVariant = std::variant<DataLinkIn<T>*, ConnectableData<T>*>;

        LinkInputMultiplexor(const std::string & name, const std::list<LinkVariant> & links)
        : BaseLinkInputMultiplexor(name) {
            for (const auto& v : links) {
                std::visit([this](auto* link) { addInput(link); }, v);
            }
        }

        inline void addInput(DataLinkIn<T> * link) {
            m_multiplex_link.insert(link);
        }

        inline void addInput(ConnectableData<T> * link) {
            m_multiplex_data.insert(link);
        }

        inline void delInput(DataLinkIn<T> * link) {
            m_multiplex_link.erase(link);
        }

        inline void delInput(ConnectableData<T> * link) {
            m_multiplex_data.erase(link);
        }

        bool canConnect(BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link)
                if (! l->canConnect(s)) return false;
            for (auto l : m_multiplex_data)
                if (! l->canConnect(s)) return false;
            return true;
        }

        void connect(BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->connect(s);
            for (auto l : m_multiplex_data) l->connect(s);
        }

        void disconnect(BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->disconnect(s);
            for (auto l : m_multiplex_data) l->disconnect(s);
        }
    private:
        std::unordered_set<DataLinkIn<T>*> m_multiplex_link;
        std::unordered_set<ConnectableData<T>*> m_multiplex_data;

    };

    template<class T>
    class SignalInputMultiplexor : public BaseSignalInputMultiplexor {
    public:
        using LinkVariant = std::variant<typename TaskInput_OnSignal<T>::Policy*, typename TaskInput_OnAnySignal::Policy *>;

        SignalInputMultiplexor(const std::string & name, const std::list<LinkVariant> & links)
        : BaseSignalInputMultiplexor(name) {
            for (const auto& v : links) {
                std::visit([this](auto* link) { addInput(link); }, v);
            }
        }

        void addInput(typename TaskInput_OnSignal<T>::Policy* link) { m_multiplex_signal.insert(link); }

        void addInput(TaskInput_OnAnySignal::Policy * link) { m_multiplex_any.insert(link); }

        void delInput(typename TaskInput_OnSignal<T>::Policy * link) { m_multiplex_signal.erase(link); }

        void delInput(TaskInput_OnAnySignal::Policy * link) { m_multiplex_any.erase(link); }

        bool canConnect(BaseSignal * s) const override {
            for (auto l : m_multiplex_signal)
                if (! l->canConnect(s)) return false;
            for (auto l : m_multiplex_any)
                if (! l->canConnect(s)) return false;
            return true;
        }

        void connect(BaseSignal * s) const override {
            for (auto l : m_multiplex_signal) l->connect(s);
            for (auto l : m_multiplex_any) l->connect(s);
        }

        void disconnect(BaseSignal * s) const override {
            for (auto l : m_multiplex_signal) l->disconnect(s);
            for (auto l : m_multiplex_any) l->disconnect(s);
        }
    private:
        std::unordered_set<typename TaskInput_OnSignal<T>::Policy *> m_multiplex_signal;
        std::unordered_set<TaskInput_OnAnySignal::Policy *> m_multiplex_any;

    };

    BaseLinkInputMultiplexor * get_multiplex_InputLink(const std::string & name) {
        for (unsigned i=0;i<m_input_link_multiplexor.size();i++) {
            if (m_input_link_multiplexor[i]->getName() == name) return m_input_link_multiplexor[i].get();
        }
        return NULL;
    }

    template<class T>
    inline BaseLinkInputMultiplexor * create_multiplex_InputLink(const std::string & name, const std::list<typename LinkInputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<BaseLinkInputMultiplexor> multiplex = std::shared_ptr<BaseLinkInputMultiplexor>(new LinkInputMultiplexor<T>(name,v));
        m_input_link_multiplexor.push_back(multiplex);
        return multiplex.get();
    }

    template<class T>
    inline BaseSignalInputMultiplexor * create_multiplex_InputSignal(const std::string & name, const std::list<typename SignalInputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<BaseSignalInputMultiplexor> multiplex = std::shared_ptr<BaseSignalInputMultiplexor>(new SignalInputMultiplexor<T>(name,v));
        m_input_signal_multiplexor.push_back(multiplex);
        return multiplex.get();
    }

private:
    std::vector<std::shared_ptr<core::BaseNode>> m_nodes;
    std::vector<BlockInput* > m_inputs;
    std::vector<BlockOutput* > m_outputs;

    std::vector<std::shared_ptr<BaseLinkInputMultiplexor>> m_input_link_multiplexor;
    std::vector<std::shared_ptr<BaseSignalInputMultiplexor>> m_input_signal_multiplexor;

    //    static void ReleaseDestroyNode(core::BaseNode *) {
    //        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
    //        //The destruction of the pointer is supposed to be handeled by the component who created it
    //        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
    //        //until the link is registered to the component it is supoosed to be valid
    //        //most of the time the pointer is a class member of this component
    //    }
};


}
