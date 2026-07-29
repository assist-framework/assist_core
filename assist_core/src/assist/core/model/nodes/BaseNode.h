#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/model/links/Interface.h>

namespace assist::core {

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public virtual Allocator, public virtual InternalDataOwner, public virtual ParamsContainer, public virtual BaseConnectableOwner  {
    friend class ObjectFactory;
    friend class BaseNodeContext;
    friend class ContainerContext;
    friend class Context;
public:
    typedef std::shared_ptr<BaseNode> SPtr;

    class InternalStreamOut {
    public:
        InternalStreamOut(BaseNode * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            if (m_object->d_printLog.getValue())
                std::cout << "\033[32m[INFO] "<<m_object->getName()<<" : \033[0m" <<str;
            std::stringstream s;
            s << "[INFO] : " << str;
            m_object->m_logs += s.str();
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        BaseNode * m_object;
        bool m_empty;
    };

    class InternalStreamErr {
    public:
        InternalStreamErr(BaseNode * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamErr & operator<<(const T & str) {
            std::cerr << "\033[31m[ERROR] "<<m_object->getName()<<" : \033[0m" <<str;
            std::stringstream s;
            s << "[ERROR] : " << str;
            m_object->m_logs += s.str();
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        BaseNode * m_object;
        bool m_empty;
    };

    class InternalStreamEndl {
    public:
        InternalStreamEndl(BaseNode * owner) : m_object(owner) {}

        friend void operator<<(InternalStreamOut & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            if (endl.m_object->d_printLog.getValue()) std::cout << std::endl;
        }

        friend void operator<<(InternalStreamErr & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            std::cerr << std::endl;
        }

        const std::string getLog() const {
            return m_object->m_logs;
        }

        void writeEndline() const {
            m_object->m_logs += '\n';
        }

        void clear() const {
            m_object->m_logs.clear();
        }

        unsigned size() const {
            return m_object->m_logs.length();
        }

    private:
        BaseNode * m_object;

    };

public:
    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    //small class to handle unique name of nodes
    class NodeNameParam {
    public:
        NodeNameParam(BaseNode * n) : m_node(n) {}

        bool update (const std::string & name);

        friend std::istream& operator >> (std::istream& in, NodeNameParam & d) {
            std::string read;
            std::getline(in,read);
            d.update(read);
            return in;
        }

        /// Write to an output stream
        friend std::ostream& operator << ( std::ostream& out, const NodeNameParam & d) {
            out << d.m_name;
            return out;
        }

        const std::string & getName() const { return m_name; }

    private:
        BaseNode * m_node;
        std::string m_name;
    };

    Params<NodeNameParam> d_name;
    Params<bool> d_printLog;


    //this method is call after full construction of object
    //it can be used to install task or check validity of data
    virtual void finalize() {
        for (auto p : getParams()) p->update_validity();
        if (auto * lc = dynamic_cast<core::BaseLinkContainer*>(this)) {
            for (auto l : lc->getDataIn()) l->update_validity();
            for (auto l : lc->getDataOut()) l->update_validity();
            for (auto l : lc->getInOutputLinks()) l->update_validity();
        }
        if (auto * tc = dynamic_cast<core::TaskContainer*>(this)) {
            for(auto task : tc->getTasks()) task->finalize_policy(task);
        }
    }

protected:
    BaseNode()
    : ParamsContainer()
    , sout(this)
    , serr(this)
    , sendl(this)
    , d_name(_init(NodeNameParam(this), "name", "Name of the component"))
    , d_printLog(_init(false, "printLog", "Print the log of the component on terminal"))
    , m_internalData(this)
    , m_context(NULL)    
    {}

    virtual void beginDelete() {}

public:

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~BaseNode() {
        BaseNode::destroySentinelle();
        //this sentinelle can be called lower in the class if needed
        //The function can be cann several time
    }

    inline void setName(const std::string & name) {
        d_name.beginEdit().update(name);
        d_name.endEdit();
    }

    virtual const char * getName() const override { return d_name.getValue().getName().c_str(); }

    virtual std::string getClassName() const { return core::helper::NameDecoder::decodeClassName(typeid(*this)); }

    virtual std::string getTemplateName() const { return core::helper::NameDecoder::decodeTemplateName(typeid(*this)); }

    virtual std::string getNamespaceName() const { return core::helper::NameDecoder::decodeNamespaceName(typeid(*this)); }

    const char * getDescription() const;

    virtual void init() {} //Called after the scene is completely loaded (before the view)

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const { return m_internalData; }

    const std::string& getInternalStream() const { return m_logs; }

    inline std::weak_ptr<BaseNode> getWptr() { return getNodeSptr(); }

    virtual Iterable<core::BaseConnectable> getConnectable() const {
        auto res = makeMultiIterable<core::BaseConnectable>();
        res.add(getConnectableParams());

        if (auto * lc = dynamic_cast<const core::BaseInterfaceContainer*>(this)) {
            res.addSingle(lc->getDataInterface());
        }

        if (auto * lc = dynamic_cast<const core::BaseLinkContainer*>(this)) {
            res.addContainer(lc->getInputLinks());
            res.addContainer(lc->getOutputLinks());
            res.addContainer(lc->getInOutputLinks());
            res.addContainer(lc->getListInputs());
            res.addContainer(lc->getListOutputs());
            res.addContainer(lc->getDataIn());
            res.addContainer(lc->getDataOut());
        }

        if (auto * tc = dynamic_cast<const core::TaskContainer*>(this)) {
            for (unsigned i=0;i<tc->getTasks().size();i++) {
                auto task = tc->getTasks()[i];
                res.addFilter(task->get_inputs(),[](BaseTaskInput * in) { return dynamic_cast<BaseConnectable*>(in); });
                res.addTransform(task->getOutputSignals(),[](BaseSignalOut * s) { return s; });
            }
        }

        return res;
    }

    virtual Iterable<Connection> getConnections() const {
        std::vector<Connection> connections;
        for (auto c : this->getConnectable()) {
            for (auto c_to : c->connectedTo()) {
                connections.push_back({c,c_to});
            }
        }
        if (!connections.empty()) return makeContainerIterable<Connection>(std::move(connections));
        else return makeEmptyIterable<Connection>();
    }

    ContainerContext * getContainerContext() const override { return m_context; }

    void registerParam(BaseParams* p) override {
        ParamsContainer::registerParam(p);
        p->create_connectable(this);
    }

    virtual bool isChild(core::BaseConnectableOwner * o) { return o == this; }

    void setContainerContext(ContainerContext *o);

protected:
    std::string m_logs;
    InternalDataContainer m_internalData;
    ContainerContext * m_context;

    inline std::shared_ptr<BaseNode> getNodeSptr() const {
        if (m_context) return m_context->findNodeSptr(this);
        return NULL;
    }

};

class BaseNodeContext : public virtual BaseNode, public ContainerContext, public virtual BaseConnectableOwner  {
    friend class BaseNode;
    friend class BaseConnectable;
    friend class ContainerContext;
    friend class LinkInputMultiplexor;
    friend class SignalInputMultiplexor;
    friend class LinkOutputMultiplexor;
    friend class SignalOutputMultiplexor;

public:

    virtual const char * getName() const override = 0;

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

    BaseMultiplexorLinkInputAccessor * findLinkInputMultiplex(const std::string & name);
    BaseMultiplexorSignalInputAccessor * findSignalInputMultiplex(const std::string & name);
    BaseMultiplexorLinkOutputAccessor * findLinkOutputMultiplex(const std::string & name);
    BaseMultiplexorSignalOutputAccessor * findSignalOutputMultiplex(const std::string & name);


    BaseMultiplexorLinkInputAccessor * createLinkInputMultiplex(const std::string & name);
    BaseMultiplexorSignalInputAccessor * createSignalInputMultiplex(const std::string & name);
    BaseMultiplexorLinkOutputAccessor * createLinkOutputMultiplex(const std::string & name);
    BaseMultiplexorSignalOutputAccessor * createSignalOutputMultiplex(const std::string & name);

    bool isChild(core::BaseConnectableOwner * o) override {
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

    bool exportInputFrom(BaseConnectable * c, BaseNodeContext * target, const std::string & name);
    bool exportOutputFrom(BaseConnectable * c,BaseNodeContext * target,const std::string & name);

    void unExportInput(BaseConnectable * in);
    void unExportOutput(BaseConnectable * out);

};


} // namespace
