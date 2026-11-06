#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

class BaseNodeContext : public virtual BaseNode, public ContainerContext, public virtual BaseConnectableOwner  {
    friend class BaseNode;
    friend class BaseConnectable;
    friend class ContainerContext;
    friend class LinkInputMultiplexor;
    friend class SignalInputMultiplexor;
    friend class LinkOutputMultiplexor;
    friend class SignalOutputMultiplexor;

public:

    const char * getName() const override = 0;

    BaseNode * getNode(std::string name) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it)->getName() == name) {
                return (*it).get();
            }
        }
        return NULL;
    }

    bool nameExists(const std::string & id) const override {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it)->getName() == id) return true;
        }

        return false;
    }

    inline std::string makeUniqueProxyName(const std::string& base) const {
        if (!proxyNameExists(base))
            return base;

        int i = 1;
        while (true) {
            std::string candidate = base + "_" + std::to_string(i);
            if (!proxyNameExists(candidate))
                return candidate;
            ++i;
        }
    }

    ContainerContext * getParent() const override { return m_context; }

    void storeNodeSPtr(std::shared_ptr<BaseNode> n) override;

    void delNodeSPtr(std::shared_ptr<BaseNode> node) override;

    Iterable<BaseNode> getNodes() const override { return makeContainerIterable<BaseNode>(m_nodes); }

    std::shared_ptr<BaseNode> findNodeSptr(const core::BaseNode * s) const override {
        for (auto n : m_nodes) {
            if (n.get() == s) return n;
        }
        return NULL;
    }

    Iterable<InputProxy> inputProxies() const { return makeContainerIterable<InputProxy>(m_proxy_input); }

    Iterable<OutputProxy> outputProxies() const { return makeContainerIterable<OutputProxy>(m_proxy_output); }

    Iterable<BaseMultiplexProxy> inputMultiplex() const {
        return makeMultiIterable<BaseMultiplexProxy>()
                .addTransform(inputLinkMultiplex(),[](const auto* v) { return (BaseMultiplexProxy*) v; })
                .addTransform(inputSignalMultiplex(),[](const auto* v) { return (BaseMultiplexProxy*) v; });
    }

    Iterable<BaseMultiplexProxy> outputMultiplex() const {
        return makeMultiIterable<BaseMultiplexProxy>()
                .addTransform(outputLinkMultiplex(),[](const auto* v) { return (BaseMultiplexProxy* ) v; })
                .addTransform(outputSignalMultiplex(),[](const auto* v) { return (BaseMultiplexProxy*) v; });
    }


    Iterable<BaseMultiplexorLinkInputAccessor> inputLinkMultiplex() const {
        return makeContainerIterable<BaseMultiplexorLinkInputAccessor>(m_multiplex_link_inputs);
    }

    Iterable<BaseMultiplexorSignalInputAccessor> inputSignalMultiplex() const {
        return makeContainerIterable<BaseMultiplexorSignalInputAccessor>(m_multiplex_signal_inputs);
    }

    Iterable<BaseMultiplexorLinkOutputAccessor> outputLinkMultiplex() const {
        return makeContainerIterable<BaseMultiplexorLinkOutputAccessor>(m_multiplex_link_outputs);
    }

    Iterable<BaseMultiplexorSignalOutputAccessor> outputSignalMultiplex() const {
        return makeContainerIterable<BaseMultiplexorSignalOutputAccessor>(m_multiplex_signal_outputs);
    }

    bool proxyNameExists(const std::string & id) const;

    InputProxy * findExportedAsInput(const BaseConnectable *c) const ;
    OutputProxy * findExportedAsOutput(const BaseConnectable * c) const;

    // Optional policy hook for models with connection-derived public pins.
    // Ordinary blocks deliberately keep their explicitly configured exports.
    virtual void onConnectionStateChanged(BaseConnectable*) {}

    BaseMultiplexorLinkInputAccessor * findLinkInputMultiplex(const std::string & name);
    BaseMultiplexorSignalInputAccessor * findSignalInputMultiplex(const std::string & name);
    BaseMultiplexorLinkOutputAccessor * findLinkOutputMultiplex(const std::string & name);
    BaseMultiplexorSignalOutputAccessor * findSignalOutputMultiplex(const std::string & name);


    BaseMultiplexorLinkInputAccessor * createLinkInputMultiplex(const std::string & name);
    BaseMultiplexorSignalInputAccessor * createSignalInputMultiplex(const std::string & name);
    BaseMultiplexorLinkOutputAccessor * createLinkOutputMultiplex(const std::string & name);
    BaseMultiplexorSignalOutputAccessor * createSignalOutputMultiplex(const std::string & name);

    bool isChild(core::BaseConnectableOwner * o) override {
        if (BaseNode::isChild(o))
            return true;

        for (auto n : getNodes()) {
            if (n->isChild(o)) return true;
        }
        return false;
    }

protected:
    std::unordered_set<std::shared_ptr<InputProxy> >  m_proxy_input;
    std::unordered_set<std::shared_ptr<OutputProxy> >  m_proxy_output;
    std::unordered_set<std::shared_ptr<BaseMultiplexorLinkInputAccessor>> m_multiplex_link_inputs;
    std::unordered_set<std::shared_ptr<BaseMultiplexorLinkOutputAccessor>> m_multiplex_link_outputs;
    std::unordered_set<std::shared_ptr<BaseMultiplexorSignalInputAccessor>> m_multiplex_signal_inputs;
    std::unordered_set<std::shared_ptr<BaseMultiplexorSignalOutputAccessor>> m_multiplex_signal_outputs;

    std::shared_ptr<BaseNode> getNodeSptr(BaseNode * node) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it).get() == node) {
                return (*it);
            }
        }
        return NULL;
    }

    static inline bool local_exportInput(BaseNodeContext * n, BaseConnectable * c, std::string name) { return n->local_exportInput(c,name); }
    static inline bool local_exportOutput(BaseNodeContext * n, BaseConnectable * c, std::string name) { return n->local_exportOutput(c,name); }
    static inline void local_unExportInput(BaseNodeContext * n, BaseConnectable * in) { n->local_unExportInput(in); }
    static inline void local_unExportOutput(BaseNodeContext * n, BaseConnectable * out) { n->local_unExportOutput(out); }

    static inline bool canExportInputFrom(BaseNodeContext * n, const BaseConnectable *c, BaseNodeContext * target, std::stringstream* err = nullptr) { return n->canExportInputFrom(c,target,err); }
    static inline bool canExportOutputFrom(BaseNodeContext * n, const BaseConnectable * c, BaseNodeContext * target, std::stringstream* err = nullptr) { return n->canExportOutputFrom(c,target,err); }

    virtual bool isDynamicExport() = 0;

    void setProxyMultiplex(BaseProxy * p,BaseMultiplexProxy * m);

private:
    std::vector<std::shared_ptr<BaseNode> > m_nodes;

    bool local_exportInput(BaseConnectable * c, std::string name);
    bool local_exportOutput(BaseConnectable * c, std::string name);

    void local_unExportInput(BaseConnectable * in);
    void local_unExportOutput(BaseConnectable * out);

    bool isMultiplexedInput(core::BaseConnectable* s, const BaseMultiplexProxy * m);
    bool isMultiplexedOutput(core::BaseConnectable* s, const BaseMultiplexProxy * m);

    bool canMultiplexInput(core::BaseConnectable* s, const BaseMultiplexProxy*, std::stringstream* err = nullptr);
    bool canMultiplexOutput(core::BaseConnectable* s, const BaseMultiplexProxy*, std::stringstream* err = nullptr);

    bool canExportInputFrom(const BaseConnectable *c, BaseNodeContext *target, std::stringstream* err = nullptr);
    bool canExportOutputFrom(const BaseConnectable *c, BaseNodeContext *target, std::stringstream* err = nullptr);

    bool addMultiplexInput(core::BaseConnectable* s,BaseMultiplexProxy * m);
    bool delMultiplexInput(core::BaseConnectable* s,BaseMultiplexProxy * m);

    bool addMultiplexOutput(core::BaseConnectable* s,BaseMultiplexProxy * m);
    bool delMultiplexOutput(core::BaseConnectable* s,BaseMultiplexProxy * m);

    bool exportInputFrom(BaseConnectable * c, BaseNodeContext * target, const std::string & name, bool existingConnection = false);
    bool exportOutputFrom(BaseConnectable * c,BaseNodeContext * target,const std::string & name, bool existingConnection = false);

    void unExportInput(BaseConnectable * in);
    void unExportOutput(BaseConnectable * out);

};


} // namespace
