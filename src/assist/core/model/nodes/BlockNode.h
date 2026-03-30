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

    // // ------------------------------------------------------------
    // // Check if a name already exists among exported pins + mux
    // // ------------------------------------------------------------
    // bool nameExists(const std::string& name) const override {
    //     for (auto& n : m_multiplex_inputs)
    //         if (n->getName() == name) return true;

    //     for (auto& n : m_multiplex_output)
    //         if (n->getName() == name) return true;

    //     return false;
    // }

    bool canDynamicExport() override {
        return false;
    }

    // BaseMultiplexProxy * get_multiplex(const std::string & name) {
    //     for (unsigned i=0;i<m_multiplex_inputs.size();i++) {
    //         if (m_multiplex_inputs[i]->getName() == name) return m_multiplex_inputs[i].get();
    //     }
    //     for (unsigned i=0;i<m_multiplex_output.size();i++) {
    //         if (m_multiplex_output[i]->getName() == name) return m_multiplex_output[i].get();
    //     }
    //     return NULL;
    // }

    template<class T>
    inline TLinkInputMultiplexor<T> * create_multiplex_InputLink(const char * name, const std::list<typename TLinkInputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<TLinkInputMultiplexor<T>> multiplex = std::shared_ptr<TLinkInputMultiplexor<T>>(new TLinkInputMultiplexor<T>(this,name,v));
        m_multiplex_link_inputs.insert(multiplex);
        return multiplex.get();
    }

    template<class T>
    inline TSignalInputMultiplexor<T> * create_multiplex_InputSignal(const char * name, const std::list<typename TSignalInputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<TSignalInputMultiplexor<T>> multiplex = std::shared_ptr<TSignalInputMultiplexor<T>>(new TSignalInputMultiplexor<T>(this,name,v));
        m_multiplex_signal_inputs.insert(multiplex);
        return multiplex.get();
    }

    inline TAnySignalInputMultiplexor * create_multiplex_InputAnySignal(const char * name, const std::list<TaskInput_OnAnySignal::Policy*> & v) {
        std::shared_ptr<TAnySignalInputMultiplexor> multiplex = std::shared_ptr<TAnySignalInputMultiplexor>(new TAnySignalInputMultiplexor(this,name,v));
        m_multiplex_signal_inputs.insert(multiplex);
        return multiplex.get();
    }

    template<class T>
    inline TLinkOutputMultiplexor<T> * create_multiplex_OutputLink(const char * name, const std::list<typename TLinkOutputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<TLinkOutputMultiplexor<T>> multiplex = std::shared_ptr<TLinkOutputMultiplexor<T>>(new TLinkOutputMultiplexor<T>(this,name,v));
        m_multiplex_link_outputs.insert(multiplex);
        return multiplex.get();
    }

    template<class T>
    inline TSignalOutputMultiplexor<T> * create_multiplex_OutputSignal(const char * name, const std::list<typename TSignalOutputMultiplexor<T>::LinkVariant> & v) {
        std::shared_ptr<TSignalOutputMultiplexor<T>> multiplex = std::shared_ptr<TSignalOutputMultiplexor<T>>(new TSignalOutputMultiplexor<T>(this,name,v));
        m_multiplex_signal_outputs.insert(multiplex);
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


    BaseMultiplexorLinkInputAccessor * createLinkInputMultiplex(const std::string & ) override { return NULL; }

    BaseMultiplexorSignalInputAccessor * createSignalInputMultiplex(const std::string & ) override { return NULL; }

    BaseMultiplexorLinkOutputAccessor * createLinkOutputMultiplex(const std::string & ) override { return NULL; }

    BaseMultiplexorSignalOutputAccessor * createSignalOutputMultiplex(const std::string & ) override { return NULL; }

// private:
    // std::vector<std::shared_ptr<BaseMultiplexAccessorInput>> m_multiplex_inputs;
    // std::vector<std::shared_ptr<BaseMultiplexAccessorOutput>> m_multiplex_output;

    // std::vector<std::shared_ptr<BaseBlockAccessor>> m_input_link_multiplexor;
    // std::vector<std::shared_ptr<BaseBlockAccessor>> m_input_signal_multiplexor;

    //    static void ReleaseDestroyNode(core::BaseNode *) {
    //        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
    //        //The destruction of the pointer is supposed to be handeled by the component who created it
    //        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
    //        //until the link is registered to the component it is supoosed to be valid
    //        //most of the time the pointer is a class member of this component
    //    }

    bool isChild(core::BaseConnectableOwner * o) override {
        for (auto n : getNodes()) {
            if (n->isChild(o)) return true;
        }
        return false;
    }
};


}
