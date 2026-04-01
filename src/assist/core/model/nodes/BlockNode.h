#pragma once

#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/links/ProxyLink.h>
#include <cstring>

namespace assist::core {

class BlockNode : public BaseNodeContext {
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

    inline InputProxy * expose_input(BaseConnectable * c, const std::string & name = "") {
        if (auto p = findExportedAsInput(c)) return p;

        std::shared_ptr<InputProxy> res;
        if(name.empty()) res = std::make_shared<InputProxy>(c,this, makeUniqueProxyName(c->getName()));
        else res = std::make_shared<InputProxy>(c, this, makeUniqueProxyName(name));

        m_proxy_input.insert(res);
        return res.get();
    }

    inline OutputProxy * expose_output(BaseConnectable * c, const std::string & name = "") {
        if (auto p = findExportedAsOutput(c)) return p;

        std::shared_ptr<OutputProxy> res;
        if(name.empty()) res = std::make_shared<OutputProxy>(c, this, makeUniqueProxyName(c->getName()));
        else res = std::make_shared<OutputProxy>(c, this, makeUniqueProxyName(name));

        m_proxy_output.insert(res);
        return res.get();
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return makeMultiIterable<core::BaseConnectable>()
                .add(getConnectableParams())
                .addTransform(m_proxy_input,[](const std::shared_ptr<InputProxy> & in) { return in->getConnectable(); })
                .addTransform(m_proxy_output,[](const std::shared_ptr<OutputProxy> & out) { return out->getConnectable(); })
                // .addTransform(m_multiplex_link_inputs,[](const std::shared_ptr<BaseMultiplexorLinkInputAccessor> & m) { return m.get(); })
                // .addTransform(m_multiplex_signal_inputs,[](const std::shared_ptr<BaseMultiplexorLinkOutputAccessor> & m) { return m.get(); })
                // .addTransform(m_multiplex_link_outputs,[](const std::shared_ptr<BaseMultiplexorSignalInputAccessor> & m) { return m.get(); })
                // .addTransform(m_multiplex_signal_outputs,[](const std::shared_ptr<BaseMultiplexorSignalOutputAccessor> & m) { return m.get(); })
                ;
    }

    void init() override {
        for (auto n : getNodes()) {
            n->init();
        }
    }

    template<class T>
    inline BaseMultiplexorLinkInputAccessor * create_multiplex_InputLink(const char * name, const std::list<std::variant<DataLinkIn<T>*, ConnectableData<T>*, DataListInput<T>* > > & links) {
        std::vector<InputProxy*> proxies;
        for (const auto& v : links) {
            std::visit([this,&proxies](auto* link) {
                if (auto p = expose_input(link)) {
                    proxies.push_back(p);
                }
            }, v);
        }

        std::shared_ptr<BaseMultiplexorLinkInputAccessor> res(new LinkInputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_link_inputs.insert(res);
        for (auto p : proxies) p->setMultiplex(res.get());
        return res.get();
    }

    template<class T>
    inline BaseMultiplexorSignalInputAccessor * create_multiplex_InputSignal(const char * name, const std::list<std::variant<typename TaskInput_OnSignal<T>::Policy *, TaskInput_OnAnySignal::Policy* > > & links) {
        std::vector<InputProxy*> proxies;
        for (const auto& v : links) {
            std::visit([this,&proxies](auto* link) {
                if (auto p = expose_input(link)) {
                    proxies.push_back(p);
                }
            }, v);
        }

        std::shared_ptr<BaseMultiplexorSignalInputAccessor> res(new SignalInputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_signal_inputs.insert(res);
        for (auto p : proxies) p->setMultiplex(res.get());
        return res.get();
    }

    inline BaseMultiplexorSignalInputAccessor * create_multiplex_InputAnySignal(const char * name, const std::list<TaskInput_OnAnySignal::Policy*> & links) {
        std::vector<InputProxy*> proxies;
        for (const auto& link : links) {
            if (auto p = expose_input(link)) {
                proxies.push_back(p);
            }
        }

        std::shared_ptr<BaseMultiplexorSignalInputAccessor> res(new SignalInputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_signal_inputs.insert(res);
        for (auto p : proxies) p->setMultiplex(res.get());
        return res.get();
    }

    template<class T>
    inline BaseMultiplexorLinkOutputAccessor * create_multiplex_OutputLink(const char * name, const std::list<DataLinkOut<T>*> & links) {
        std::vector<OutputProxy*> proxies;
        for (const auto& link : links) {
            if (auto p = expose_output(link)) {
                proxies.push_back(p);
            }
        }

        std::shared_ptr<BaseMultiplexorLinkOutputAccessor> res(new LinkOutputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_link_outputs.insert(res);
        for (auto p : proxies) p->setMultiplex(res.get());
        return res.get();
    }

    template<class T>
    inline BaseMultiplexorSignalOutputAccessor * create_multiplex_OutputSignal(const char * name, const std::list<SignalOut<T>*> & links) {
        std::vector<OutputProxy*> proxies;
        for (const auto& link : links) {
            if (auto p = expose_output(link)) {
                proxies.push_back(p);
            }
        }

        std::shared_ptr<BaseMultiplexorSignalOutputAccessor> res(new SignalOutputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_signal_outputs.insert(res);
        for (auto p : proxies) p->setMultiplex(res.get());
        return res.get();
    }

    bool isChild(core::BaseConnectableOwner * o) override {
        for (auto n : getNodes()) {
            if (n->isChild(o)) return true;
        }
        return false;
    }

private:
    BaseMultiplexorLinkInputAccessor * createLinkInputMultiplex(const std::string & ) override { return NULL; }

    BaseMultiplexorSignalInputAccessor * createSignalInputMultiplex(const std::string & ) override { return NULL; }

    BaseMultiplexorLinkOutputAccessor * createLinkOutputMultiplex(const std::string & ) override { return NULL; }

    BaseMultiplexorSignalOutputAccessor * createSignalOutputMultiplex(const std::string & ) override { return NULL; }


    bool canMultiplexInput(core::BaseConnectable* s, const BaseMultiplexProxy * ) override {
        auto proxy = findExportedAsInput(s);
        if (proxy) return true;
        return s->canExportInputToContext(this);
    }

    bool isMultiplexedInput(core::BaseConnectable* s, const BaseMultiplexProxy * m) override {
        auto prox = findExportedAsInput(s);
        if (prox == NULL) return false;
        return prox->getMultiplex() == m;
    }

    bool addMultiplexInput(core::BaseConnectable* s,BaseMultiplexProxy * m) override {
        s->exportInputToContext(this);
        auto prox = findExportedAsInput(s);
        if (!prox) return false;
        prox->setMultiplex(m);
        return true;
    }

    bool delMultiplexInput(core::BaseConnectable* s,BaseMultiplexProxy * m) override {
        auto prox = findExportedAsInput(s);
        if (!prox) return false;
        if (prox->getMultiplex() != m) return false;
        prox->setMultiplex(NULL);
        return true;
    }

    bool canMultiplexOutput(core::BaseConnectable* s, const BaseMultiplexProxy * ) override {
        auto proxy = findExportedAsOutput(s);
        if (proxy) return true;
        return s->canExportOutputToContext(this);
    }

    bool isMultiplexedOutput(core::BaseConnectable* s, const BaseMultiplexProxy * m) override {
        auto prox = findExportedAsOutput(s);
        if (prox == NULL) return false;
        return prox->getMultiplex() == m;
    }

    bool addMultiplexOutput(core::BaseConnectable* s,BaseMultiplexProxy * m) override {
        s->exportOutputToContext(this);
        auto prox = findExportedAsOutput(s);
        if (!prox) return false;
        prox->setMultiplex(m);
        return true;
    }

    bool delMultiplexOutput(core::BaseConnectable* s,BaseMultiplexProxy * m) override {
        auto prox = findExportedAsOutput(s);
        if (!prox) return false;
        if (prox->getMultiplex() != m) return false;
        prox->setMultiplex(NULL);
        return true;
    }

    bool canExportInputFrom(const BaseConnectable * , BaseNodeContext * ) override {return false; }

    bool exportInputFrom(BaseConnectable * , BaseNodeContext * , const std::string & ) override { return false; }

    bool canExportOutputFrom(const BaseConnectable * , BaseNodeContext * ) override { return false; }

    bool exportOutputFrom(BaseConnectable * ,BaseNodeContext * ,const std::string & ) override { return false; }
};


}
