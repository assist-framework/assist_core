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

    template<class... Args>
    struct BlockInit {

        BlockInit(const std::string& n, BlockNode* b, Args&&... a)
            : name(n)
            , block(b)
            , args(std::forward<Args>(a)...)
        {}

        template<class T>
        operator T&() const {
            return *instantiate<T>();
        }

        template<class T>
        operator T*() const {
            return instantiate<T>();
        }

        template<typename T>
        T* instantiate() const {
            auto res = std::apply(
                [](auto&&... a) {
                    return std::make_shared<T>(std::forward<decltype(a)>(a)...);
                },
                args
            );

            block->moveNode(res);
            res->setName(name);
            return res.get();
        }

        std::string name;
        BlockNode* block;
        std::tuple<Args...> args;
    };

    template<class... Args>
    auto init_node(const char* name, Args&&... args) {
        return BlockInit<Args...>(name, this, std::forward<Args>(args)...);
    }

    template<class T, class... Args>
    T* create_node(const char* name, Args&&... args)
    {
        auto res = std::make_shared<T>(std::forward<Args>(args)...);

        this->moveNode(res);
        res->setName(name);

        return res.get();
    }

    const char * getName() const override { return d_name.getValue().getName().c_str(); }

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
            .add(BaseNode::getConnectable())
            .addTransform(m_proxy_input,[](const std::shared_ptr<InputProxy> & in) { return in->getConnectable(); })
            .addTransform(m_proxy_output,[](const std::shared_ptr<OutputProxy> & out) { return out->getConnectable(); })
        ;
    }

    Iterable<Connection> getConnections() const override {
        auto res = makeMultiIterable<Connection>();

        std::vector<Connection> connections;
        for (auto c : getConnectableParams()) {
            for (auto c_to : c->connectedTo()) {
                connections.push_back({c,c_to});
            }
        }

        if (!connections.empty())
            res.addContainer(std::move(connections));

        for (auto n : getNodes()) {
            auto it_child = n->getConnections();
            if (! it_child.empty()) res.add(std::move(it_child));
        }

        return res;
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
        for (auto p : proxies) setProxyMultiplex(p,res.get());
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
        for (auto p : proxies) setProxyMultiplex(p,res.get());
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
        for (const auto& link : links) {
            res->addMultiplex(link);
        }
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
        for (auto p : proxies) setProxyMultiplex(p,res.get());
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
        for (auto p : proxies) setProxyMultiplex(p,res.get());
        return res.get();
    }

    bool isDynamicExport() override { return false; }

};


class BlockTaskNode : public BlockNode
                    , public virtual core::BaseLocalTask
                    , public virtual core::BaseLinkContainer
                    , public virtual core::SignalContainer
                    , public core::TaskContainer {
public:
    BlockTaskNode() { register_task(this); }
    inline const char * getName() const override { return core::BlockNode::getName(); }
    inline const char * getHelp() const override { return BaseNode::getDescription(); }
    inline unsigned execID() override { return 0; }
    inline BaseConnectableOwner * getConnectableOwner() const override { return (BaseConnectableOwner *) this; }


};

}
