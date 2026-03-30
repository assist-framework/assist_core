#pragma once

#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/links/ProxyLink.h>

namespace assist::core {

class GroupNode : public virtual BaseNode, public virtual BaseNodeContext {
public:

    static const char* getDescription() { return "Group node to structure the graph"; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return BaseNode::getName();}

    ContainerContext * getParent() const override { return m_context; }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return makeMultiIterable<core::BaseConnectable>()
                .add(getConnectableParams())
                .addTransform(m_proxy_input,[](const std::shared_ptr<InputProxy> & in) { return in->getConnectable(); })
                .addTransform(m_proxy_output,[](const std::shared_ptr<OutputProxy> & out) { return out->getConnectable(); })
                ;
                // .addContainer(m_exported_inputs)
                // .addContainer(m_exported_outputs);
    }

    bool canDynamicExport() override {
        return true;
    }

    virtual Iterable<Connection> getConnections() const {
        auto res = makeMultiIterable<Connection>();

        std::vector<Connection> connections;
        for (auto c : getConnectableParams()) {
            for (auto c_to : c->connectedTo()) {
                connections.push_back({c,c_to});
            }
        }

        // //search through proxies only since all external connections must be exposed there
        // for (auto in : m_proxy_input) {
        //    auto c = in->getConnectable();
        //    for (auto c_to : c->connectedTo()) {
        //        if (c_to->getConnectableOwner()->getContainerContext()->isParent(this)) continue;
        //        connections.push_back({c,c_to});
        //    }
        // }

        // //search through proxies only since all external connections must be exposed there
        // for (auto in : m_proxy_output) {
        //    auto c = in->getConnectable();
        //    for (auto c_to : c->connectedTo()) {
        //        if (c_to->getConnectableOwner()->getContainerContext()->isParent(this)) continue;
        //        connections.push_back({c,c_to});
        //    }
        // }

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


    BaseMultiplexorLinkInputAccessor * createLinkInputMultiplex(const std::string & name) override {
        std::shared_ptr<BaseMultiplexorLinkInputAccessor> res(new LinkInputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_link_inputs.insert(res);
        return res.get();
    }

    BaseMultiplexorSignalInputAccessor * createSignalInputMultiplex(const std::string & name) override {
        std::shared_ptr<BaseMultiplexorSignalInputAccessor> res(new SignalInputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_signal_inputs.insert(res);
        return res.get();
    }

    BaseMultiplexorLinkOutputAccessor * createLinkOutputMultiplex(const std::string & name) override {
        std::shared_ptr<BaseMultiplexorLinkOutputAccessor> res(new LinkOutputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_link_outputs.insert(res);
        return res.get();
    }

    BaseMultiplexorSignalOutputAccessor * createSignalOutputMultiplex(const std::string & name) override {
        std::shared_ptr<BaseMultiplexorSignalOutputAccessor> res(new SignalOutputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_signal_outputs.insert(res);
        return res.get();
    }

    bool isChild(core::BaseConnectableOwner * o) override {
        for (auto n : getNodes()) {
            if (n->isChild(o)) return true;
        }
        return false;
    }
};

}

