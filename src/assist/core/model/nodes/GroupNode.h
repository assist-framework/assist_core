#pragma once

#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/links/ProxyLink.h>

namespace assist::core {

class GroupNode : public BaseNodeContext {
public:

    Params<bool> d_dynamic;

    GroupNode()
    : d_dynamic(_init(true, "dynamic","Set the group in dynamic mode (can or not export proxies/multiplex"))
    {}

    static const char* getDescription() { return "Group node to structure the graph"; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return BaseNode::getName();}

    ContainerContext * getParent() const override { return m_context; }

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

    virtual Iterable<Connection> getConnections() const {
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

    bool isChild(core::BaseConnectableOwner * o) override {
        for (auto n : getNodes()) {
            if (n->isChild(o)) return true;
        }
        return false;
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

    bool canDynamicExport() { return d_dynamic.getValue(); }

    bool canMultiplexInput(core::BaseConnectable* s, const BaseMultiplexProxy*, std::stringstream* err = nullptr) override {
        auto proxy = findExportedAsInput(s);
        if (proxy) return true;

        return s->canExportInputToContext(this, err);
    }

    bool canMultiplexOutput(core::BaseConnectable* s, const BaseMultiplexProxy*, std::stringstream* err = nullptr) override {
        auto proxy = findExportedAsOutput(s);
        if (proxy) return true;

        return s->canExportOutputToContext(this, err);
    }

    bool canExportInputFrom(const BaseConnectable *c, BaseNodeContext *target, std::stringstream* err = nullptr) override {
        if (!findExportedAsInput(c)) {
            if (!canDynamicExport()) {
                if (err) *err << "Export input failed: dynamic export not allowed.";
                return false;
            }
        }

        if (this == target) return true;

        auto parent = dynamic_cast<BaseNodeContext*>(getParent());
        if (!parent) {
            if (err) *err << "Export input failed: invalid parent context.";
            return false;
        }

        return BaseNodeContext::canExportInputFrom(parent, c, target, err);
    }

    bool canExportOutputFrom(const BaseConnectable *c, BaseNodeContext *target, std::stringstream* err = nullptr) override {
        if (!findExportedAsOutput(c)) {
            if (!canDynamicExport()) {
                if (err) *err << "Export output failed: dynamic export not allowed.";
                return false;
            }
        }

        if (this == target) return true;

        auto parent = dynamic_cast<BaseNodeContext*>(getParent());
        if (!parent) {
            if (err) *err << "Export output failed: invalid parent context.";
            return false;
        }

        return BaseNodeContext::canExportOutputFrom(parent, c, target, err);
    }

    bool addMultiplexInput(core::BaseConnectable* s,BaseMultiplexProxy * m) override {
        s->exportInputToContext(this);
        auto prox = findExportedAsInput(s);
        if (!prox) return false;
        prox->m_multiplex = m;
        return true;
    }

    bool delMultiplexInput(core::BaseConnectable* s,BaseMultiplexProxy * m) override {
        auto prox = findExportedAsInput(s);
        if (!prox) return false;
        if (prox->getMultiplex() != m) return false;
        prox->m_multiplex = NULL;
        return true;
    }

    bool addMultiplexOutput(core::BaseConnectable* s,BaseMultiplexProxy * m) override {
        s->exportOutputToContext(this);
        auto prox = findExportedAsOutput(s);
        if (!prox) return false;
        prox->m_multiplex = m;
        return true;
    }

    bool delMultiplexOutput(core::BaseConnectable* s,BaseMultiplexProxy * m) override {
        auto prox = findExportedAsOutput(s);
        if (!prox) return false;
        if (prox->getMultiplex() != m) return false;
        prox->m_multiplex = NULL;
        return true;
    }


    bool exportInputFrom(BaseConnectable * c, BaseNodeContext * target, const std::string & name) override {
        core::ContainerContext * ctx = this;
        while (ctx != NULL) {
            auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
            if (! node_ctx) return false;

            if (node_ctx == target) return BaseNodeContext::local_exportInput(node_ctx, c,name);
            else BaseNodeContext::local_exportInput(node_ctx, c,name);

            ctx = ctx->getParent();
        }
        return true;
    }

    bool exportOutputFrom(BaseConnectable * c,BaseNodeContext * target,const std::string & name) override {
        core::ContainerContext * ctx = this;
        while (ctx != NULL) {
            auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
            if (! node_ctx) return false;

            if (node_ctx == target) return BaseNodeContext::local_exportOutput(node_ctx,c,name);
            else BaseNodeContext::local_exportOutput(node_ctx,c,name);

            ctx = ctx->getParent();
        }
        return true;
    }
};

}

