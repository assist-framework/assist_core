#pragma once

#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/links/ProxyLink.h>
#include <cstring>

namespace assist::core {

class BlockNode : public BaseNode, public BaseNodeContext {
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
            res->setContainerContext(block);
            res->setName(name);
            res->finalize();
            return *res;
        }

        std::string name;
        BlockNode * block;
    };



    ContainerContext * getParent() const override { return m_context; }

    const char * getName() const override { return d_name.getValue().getName().c_str(); }

    BlockInit add_node(const char * name) { return BlockInit(name,this); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    template<class T>
    inline void expose_input(T * c, const char* name = NULL) {
        if (name) m_proxy_input.insert(std::shared_ptr<InputProxy>(new InputProxy(c,this, name)));
        else m_proxy_input.insert(std::shared_ptr<InputProxy>(new InputProxy(c,this, c->getName())));
    }

    template<class T>
    inline void expose_output(T * c, const char* name = NULL) {
        if (name) m_proxy_output.insert(std::shared_ptr<OutputProxy>(new OutputProxy(c,this, name)));
        else m_proxy_output.insert(std::shared_ptr<OutputProxy>(new OutputProxy(c,this, c->getName())));
    }

    // ------------------------------------------------------------
    // Check if a name already exists among exported pins + mux
    // ------------------------------------------------------------
    bool nameExists(const std::string& name) const override {
        for (auto& n : m_multiplex_inputs)
            if (n->getName() == name) return true;

        for (auto& n : m_multiplex_output)
            if (n->getName() == name) return true;

        return false;
    }

    template<class T>
    class LinkInputMultiplexor : public BaseMultiplexorLinkInputAccessor {
    public:
        using LinkVariant = std::variant<DataLinkIn<T>*, ConnectableData<T>*, DataListInput<T>* >;

        LinkInputMultiplexor(BlockNode * owner,const char * name,const std::list<LinkVariant> & links)
        : BaseMultiplexorLinkInputAccessor(owner,name) {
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

        inline void addInput(DataListInput<T> * link) {
            m_multiplex_list.insert(link);
        }


        inline void delInput(DataLinkIn<T> * link) {
            m_multiplex_link.erase(link);
        }

        inline void delInput(ConnectableData<T> * link) {
            m_multiplex_data.erase(link);
        }

        inline void delInput(DataListInput<T> * link) {
            m_multiplex_data.erase(link);
        }

        bool canConnect(BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link)
                if (! l->canConnect(s)) return false;
            for (auto l : m_multiplex_data)
                if (! l->canConnect(s)) return false;
            for (auto l : m_multiplex_list)
                if (! l->canConnect(s)) return false;
            return true;
        }

        void connect(BaseDataSignal * s) const override {
            // if (! validate_connection(s)) return;
            for (auto l : m_multiplex_link) l->connect(s);
            for (auto l : m_multiplex_data) l->connect(s);
            for (auto l : m_multiplex_list) l->connect(s);
        }

        void disconnect(BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->disconnect(s);
            for (auto l : m_multiplex_data) l->disconnect(s);
            for (auto l : m_multiplex_list) l->disconnect(s);
        }

        bool canMultiplex(BaseDataSignal * s) const override {
            return false;
        }

        bool isMultiplexed(BaseDataSignal * s) const override {
            return false;
        }

        void addMultiplex(BaseDataSignal * s) override {

        }

        void delMultiplex(BaseDataSignal * s) override {

        }

        bool canMultiplex(BaseDataLinkIn* s) const override {
            return false;
        }

        bool isMultiplexed(BaseDataLinkIn* s) const override {
            return false;
        }

        void addMultiplex(BaseDataLinkIn* s) override {

        }

        void delMultiplex(BaseDataLinkIn* s) override {

        }

        bool canMultiplex(BaseDataListInput* s) const override {
            return false;
        }

        bool isMultiplexed(BaseDataListInput* s) const override {
            return false;
        }

        void addMultiplex(BaseDataListInput* s) override {

        }

        void delMultiplex(BaseDataListInput* s) override {

        }


        const std::type_info& getOwnerTypeInfo() const override {  return typeid(T); }

        bool canExportInput() const override { return true; }

        bool canExportOutput() const override { return false; }

    private:
        std::unordered_set<DataLinkIn<T>*> m_multiplex_link;
        std::unordered_set<ConnectableData<T>*> m_multiplex_data;
        std::unordered_set<DataListInput<T>*> m_multiplex_list;

    };

    template<class T>
    class SignalInputMultiplexor : public BaseMultiplexorSignalInputAccessor {
    public:
        SignalInputMultiplexor(BlockNode * owner,const char * name, const std::list<TaskInput_BaseConnectable*> & links)
        : BaseMultiplexorSignalInputAccessor(owner,name) {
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

        bool canMultiplex(TaskInput_BaseConnectable * s) const override {
            return false;
        }

        bool isMultiplexed(TaskInput_BaseConnectable * s) const override {
            return false;
        }

        void addMultiplex(TaskInput_BaseConnectable * s) override {

        }

        void delMultiplex(TaskInput_BaseConnectable * s) override {

        }


        const std::type_info& getOwnerTypeInfo() const override {  return typeid(T); }

        bool canExportInput() const override { return true; }

        bool canExportOutput() const override { return false; }

    private:
        std::unordered_set<typename TaskInput_OnSignal<T>::Policy *> m_multiplex_signal;
        std::unordered_set<TaskInput_OnAnySignal::Policy *> m_multiplex_any;

    };

    class AnySignalInputMultiplexor : public BaseMultiplexorSignalInputAccessor {
    public:

        AnySignalInputMultiplexor(BlockNode * owner,const char * name, const std::list<TaskInput_OnAnySignal::Policy*> & links)
        : BaseMultiplexorSignalInputAccessor(owner,name) {
            for (const auto& v : links) {
                addInput(v);
            }
        }

        void addInput(TaskInput_OnAnySignal::Policy * link) { m_multiplex_any.insert(link); }

        void delInput(TaskInput_OnAnySignal::Policy * link) { m_multiplex_any.erase(link); }

        bool canConnect(BaseSignal * s) const override {
            for (auto l : m_multiplex_any)
                if (! l->canConnect(s)) return false;
            return true;
        }

        void connect(BaseSignal * s) const override {
            for (auto l : m_multiplex_any) l->connect(s);
        }

        void disconnect(BaseSignal * s) const override {
            for (auto l : m_multiplex_any) l->disconnect(s);
        }

        bool canMultiplex(TaskInput_BaseConnectable * s) const override {
            return false;
        }

        bool isMultiplexed(TaskInput_BaseConnectable * s) const override {
            return false;
        }

        void addMultiplex(TaskInput_BaseConnectable * s) override {

        }

        void delMultiplex(TaskInput_BaseConnectable * s) override {

        }

        Iterable<BaseConnectable> connectedTo() const override {
            return makeEmptyIterable<BaseConnectable>();
        }

        const std::type_info& getOwnerTypeInfo() const override {  return typeid(TaskInput_OnAnySignal::Policy); }

        bool canExportInput() const override { return true; }

        bool canExportOutput() const override { return false; }


    private:
        std::unordered_set<TaskInput_OnAnySignal::Policy *> m_multiplex_any;
    };

    template<class T>
    class LinkOutputMultiplexor : public BaseMultiplexorLinkOutputAccessor {
    public:
        LinkOutputMultiplexor(BlockNode * owner,const char * name,const std::list<DataLinkOut<T>*> & links)
        : BaseMultiplexorLinkInputAccessor(owner,name) {
            for (const auto& v : links) {
                addOutput(v);
            }
        }

        inline void addOutput(DataLinkOut<T> * link) {
            m_multiplex_link.insert(link);
        }

        inline void delOutput(DataLinkOut<T> * link) {
            m_multiplex_link.erase(link);
        }

        bool canConnect(BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link)
                if (! l->canConnect(s)) return false;
            return true;
        }

        void connect(BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->connect(s);
        }

        void disconnect(BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->disconnect(s);
        }

        bool canMultiplex(BaseDataLinkOut * s) const override {
            return false;
        }

        bool isMultiplexed(BaseDataLinkOut * s) const override {
            return false;
        }

        void addMultiplex(BaseDataLinkOut * s) override {

        }

        void delMultiplex(BaseDataLinkOut * s) override {

        }

        const std::type_info& getOwnerTypeInfo() const override {  return typeid(T); }

        bool canExportInput() const override { return false; }

        bool canExportOutput() const override { return true; }


    private:
        std::unordered_set<DataLinkOut<T>*> m_multiplex_link;
    };

    template<class T>
    class SignalOutputMultiplexor : public BaseMultiplexorSignalOutputAccessor {
    public:

        SignalOutputMultiplexor(BlockNode * owner,const char * name, const std::list<SignalOut<T>*> & links)
        : BaseMultiplexorSignalInputAccessor(owner,name) {
            for (auto& v : links) {
                addOutput(v);
            }
        }

        void addOutput(SignalOut<T>* link) { m_multiplex_signal.insert(link); }

        void delOutput(SignalOut<T>* link) { m_multiplex_signal.erase(link); }

        bool canConnect(core::TaskInput_BaseConnectable * s) const override {
            for (auto l : m_multiplex_signal)
                if (! l->canConnect(s)) return false;
            return true;
        }

        void connect(core::TaskInput_BaseConnectable * s) const override {
            for (auto l : m_multiplex_signal) l->connect(s);
        }

        void disconnect(core::TaskInput_BaseConnectable * s) const override {
            for (auto l : m_multiplex_signal) l->disconnect(s);
        }

        bool canMultiplex(BaseSignalOut * s) const override {
            return false;
        }

        bool isMultiplexed(BaseSignalOut * s) const override {
            return false;
        }

        void addMultiplex(BaseSignalOut * s) override {

        }

        void delMultiplex(BaseSignalOut * s) override {

        }

        const std::type_info& getOwnerTypeInfo() const override {  return typeid(T); }

        bool canExportInput() const override { return false; }

        bool canExportOutput() const override { return true; }

    private:
        std::unordered_set<SignalOut<T>*> m_multiplex_signal;

    };

    bool canDynamicExport() override {
        return false;
    }

    BaseMultiplexProxy * get_multiplex(const std::string & name) {
        for (unsigned i=0;i<m_multiplex_inputs.size();i++) {
            if (m_multiplex_inputs[i]->getName() == name) return m_multiplex_inputs[i].get();
        }
        for (unsigned i=0;i<m_multiplex_output.size();i++) {
            if (m_multiplex_output[i]->getName() == name) return m_multiplex_output[i].get();
        }
        return NULL;
    }

    template<class T>
    inline LinkInputMultiplexor<T> * create_multiplex_InputLink(const char * name, const std::list<typename LinkInputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<LinkInputMultiplexor<T>> multiplex = std::shared_ptr<LinkInputMultiplexor<T>>(new LinkInputMultiplexor<T>(this,name,v));
        m_multiplex_inputs.push_back(multiplex);
        return multiplex.get();
    }

    template<class T>
    inline SignalInputMultiplexor<T> * create_multiplex_InputSignal(const char * name, const std::list<typename SignalInputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<SignalInputMultiplexor<T>> multiplex = std::shared_ptr<SignalInputMultiplexor<T>>(new SignalInputMultiplexor<T>(this,name,v));
        m_multiplex_inputs.push_back(multiplex);
        return multiplex.get();
    }

    inline AnySignalInputMultiplexor * create_multiplex_InputAnySignal(const char * name, const std::list<TaskInput_OnAnySignal::Policy*> & v) {
        std::shared_ptr<AnySignalInputMultiplexor> multiplex = std::shared_ptr<AnySignalInputMultiplexor>(new AnySignalInputMultiplexor(this,name,v));
        m_multiplex_inputs.push_back(multiplex);
        return multiplex.get();
    }

    template<class T>
    inline LinkOutputMultiplexor<T> * create_multiplex_OutputLink(const char * name, const std::list<typename LinkOutputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<LinkOutputMultiplexor<T>> multiplex = std::shared_ptr<LinkOutputMultiplexor<T>>(new LinkOutputMultiplexor<T>(this,name,v));
        m_multiplex_output.push_back(multiplex);
        return multiplex.get();
    }

    template<class T>
    inline SignalOutputMultiplexor<T> * create_multiplex_OutputSignal(const char * name, const std::list<typename SignalOutputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<SignalOutputMultiplexor<T>> multiplex = std::shared_ptr<SignalOutputMultiplexor<T>>(new SignalOutputMultiplexor<T>(this,name,v));
        m_multiplex_output.push_back(multiplex);
        return multiplex.get();
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return makeMultiIterable<core::BaseConnectable>()
                .add(getConnectableParams());
                // .addTransform(m_proxy_input,[](const std::shared_ptr<ProxyInput> & in) { return in.get(); })
                // .addTransform(m_proxy_output,[](const std::shared_ptr<ProxyOutput> & out) { return out.get(); })
                // .addTransform(m_multiplex_inputs,[](const std::shared_ptr<BaseMultiplexAccessorInput> & out) { return out.get(); })
                // .addTransform(m_multiplex_output,[](const std::shared_ptr<BaseMultiplexAccessorOutput> & out) { return out.get(); });
    }

    void init() override {
        for (auto n : getNodes()) {
            n->init();
        }
    }


private:
    std::vector<std::shared_ptr<BaseMultiplexAccessorInput>> m_multiplex_inputs;
    std::vector<std::shared_ptr<BaseMultiplexAccessorOutput>> m_multiplex_output;

    // std::vector<std::shared_ptr<BaseBlockAccessor>> m_input_link_multiplexor;
    // std::vector<std::shared_ptr<BaseBlockAccessor>> m_input_signal_multiplexor;

    //    static void ReleaseDestroyNode(core::BaseNode *) {
    //        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
    //        //The destruction of the pointer is supposed to be handeled by the component who created it
    //        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
    //        //until the link is registered to the component it is supoosed to be valid
    //        //most of the time the pointer is a class member of this component
    //    }
};


}
