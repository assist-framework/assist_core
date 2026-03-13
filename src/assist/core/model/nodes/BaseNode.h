#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/links/Params.h>

namespace assist::core {

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public virtual Allocator, public virtual InternalDataOwner, public virtual ParamsContainer, public virtual BaseConnectableOwner  {
    friend class ObjectFactory;
    friend class BaseNodeContext;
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
            m_object->stream << "[INFO] : " << str;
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
            m_object->stream << "[ERROR] : " << str;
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
            return m_object->stream.str();
        }

        void writeEndline() const {
            m_object->stream << std::endl;
        }

        void clear() const {
            m_object->stream = std::stringstream();
        }

        unsigned size() const {
            return m_object->stream.str().length();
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
    virtual void finalize() {}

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


public:

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~BaseNode() {
        destroySentinelle();
        //this sentinelle can be called lower in the class if needed
        //The function can be cann several time
    }


    inline void setName(const std::string & name) {
        d_name.beginEdit().update(name);
        d_name.endEdit();
    }

    virtual const char * getName() const { return d_name.getValue().getName().c_str(); }

    virtual std::string getClassName() const { return core::helper::NameDecoder::decodeClassName(typeid(*this)); }

    virtual std::string getTemplateName() const { return core::helper::NameDecoder::decodeTemplateName(typeid(*this)); }

    virtual std::string getNamespaceName() const { return core::helper::NameDecoder::decodeNamespaceName(typeid(*this)); }

    const char * getDescription() const;

    virtual void init() {} //Called after the scene is completely loaded (before the view)

    virtual bool canCast(const std::type_info & dst) const { return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),dst); }

    virtual void * cast(const std::type_info & dst) { return core::helper::AbiCast::abi_dynamic_cast(this,typeid(BaseNode),dst); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const { return m_internalData; }

    const std::stringstream& getInternalStream() const { return stream; }

    void setContainerContext(ContainerContext *o);

    std::weak_ptr<BaseNode> getWptr();

    virtual Iterable<core::BaseConnectable> getConnectable() const = 0;

    ContainerContext * getContainerContext() const override { return m_context; }

    void registerParam(BaseParams* p) override {
        ParamsContainer::registerParam(p);
        p->create_connectable(this);
    }

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    ContainerContext * m_context;
};


class BaseNodeContext : public ContainerContext, public virtual BaseConnectableOwner  {
    friend class BaseNode;

private:
    template<typename Proxy_t> // CRTP to avoid code redundancy
    class Proxy : public InternalDataOwner {
    public:
        Proxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name)
        : m_owner(owner)
        , m_parent(nullptr)
        , m_connectable(c)
        , m_internalData(this) {
            setName(name);
        }

        const char * getName() const { return m_name.c_str(); }

        const char * getHelp() const { return "Accessor to internal pin (either in/out or multiplexors)"; }

        const std::type_info& getTypeInfo() const { return typeid(*this); }

        InternalDataContainer & internalData() { return m_internalData; }

        void setName(const std::string & name) { m_name = m_owner->makeUniqueName(name); }

        inline BaseNodeContext * getNodeContext() { return m_owner; }

        inline BaseConnectable* getConnectable() { return m_connectable; }

        inline Proxy_t * getParent() { return m_parent; }

    private:
        std::string m_name;
        BaseNodeContext * m_owner;
        Proxy_t * m_parent;
        core::BaseConnectable * m_connectable;
        InternalDataContainer m_internalData;
    };

public:

    class InputProxy : public Proxy<InputProxy> {
    public:
        InputProxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name) : Proxy(c, owner, name) {
            std::cout << "created InputProxy\n";
        }
        InputProxy(core::BaseConnectable * c,BaseNodeContext * owner) : InputProxy(c,owner,c->getName()) {
            std::cout << "created InputProxy\n";
        }
    };

    class OutputProxy : public Proxy<OutputProxy> {
    public:
        OutputProxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name) : Proxy(c, owner,name) {
            std::cout << "created OutputProxy\n";
        }
        OutputProxy(core::BaseConnectable * c,BaseNodeContext * owner) : OutputProxy(c,owner,c->getName()) {
            std::cout << "created OutputProxy\n";
        }
    };

    virtual const char * getName() const = 0;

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

    void addNode(std::shared_ptr<BaseNode> n) override {
        if (n==NULL) {
            std::cerr << "Cannot add a NULL node" << std::endl;
            return;
        }

//        if (n->getName().empty()) generateName(n);
//        if (! isFreeId(n->getName())) generateName(n);
//        if (n->getName().find(".") != std::string::npos) generateName(n);

        if (n->m_context) {
            if (n->m_context != this) {
                auto sptr = n->m_context->getNodeSptr(n.get());
                n->m_context->delNode(sptr);
            }
        }

        n->m_context = this;

        n->d_name.beginEdit().update(makeUniqueName(n->getClassName()));
        n->d_name.endEdit();

        m_nodes.push_back(n);
    }

    void delNode(std::shared_ptr<BaseNode> node) override {
        m_nodes.erase(std::remove(m_nodes.begin(), m_nodes.end(), node), m_nodes.end());
        for (auto c : node->getConnectable()) {
            delInputProxy(c);
            delOutputProxy(c);
        }
    }

    Iterable<BaseNode> getNodes() const override { return makeContainerIterable<BaseNode>(m_nodes); }

    std::shared_ptr<BaseNode> getNodeSptr(core::BaseNode * s) const override {
        for (auto n : m_nodes) {
            if (n.get() == s) return n;
        }
        return NULL;
    }

    Iterable<InputProxy> inputProxies() const {
        return makeContainerIterable<InputProxy>(m_proxy_input);
    }

    Iterable<OutputProxy> outputProxies() const {
        return makeContainerIterable<OutputProxy>(m_proxy_output);
    }

    // Iterable<BaseConnectable> connectableProxies() const {
    //     return makeMultiIterable<BaseConnectable>()
    //             .addContainer(m_proxy_input)
    //             .addContainer(m_proxy_output);
    // }

    // const Iterable<ProxyInput> proxyInputs() { return m_inputs; }

    // const Iterable<ProxyOutput> proxyOutputs() { return m_outputs; }

    // template<class T>
    // inline void expose_input(T * c, const char* name = NULL) {
    //     if (name) m_inputs.push_back(std::shared_ptr<BaseBlockAccessorInput>(new BlockInput(c,this, name)));
    //     else m_inputs.push_back(std::shared_ptr<BaseBlockAccessorInput>(new BlockInput(c,this, c->getName())));
    // }

    // template<class T>
    // inline void expose_output(T * c, const char* name = NULL) {
    //     if (name) m_outputs.push_back(std::shared_ptr<BaseBlockAccessorOutput>(new BlockOutput(c,this, name)));
    //     else m_outputs.push_back(std::shared_ptr<BaseBlockAccessorOutput>(new BlockOutput(c,this, c->getName())));
    // }

    // TODO : temporary virtual so Group automatically creates proxies when needed
    virtual InputProxy * isExportedAsInput(BaseConnectable * c) {
        for(auto in : m_proxy_input) {
            if(in->getConnectable() == c) return in.get();
        }
        return nullptr;
    }
    InputProxy * exportInput(BaseConnectable * c, std::string name = "") {
        // if(auto * i = isExportedAsInput(c)) return i;

        std::shared_ptr<InputProxy> res;
        
        if(name.empty()) res = std::make_shared<InputProxy>(c,this);
        else res = std::make_shared<InputProxy>(c,this, name);

        m_proxy_input.insert(res);
        return res.get();
    }

    // TODO : temporary virtual so Group automatically creates proxies when needed
    virtual OutputProxy * isExportedAsOutput(BaseConnectable * c) {
        for(auto out : m_proxy_output) {
            if(out->getConnectable() == c) return out.get();
        }
        return nullptr;
    }
    OutputProxy * exportOutput(BaseConnectable * c, std::string name = "") {
        // if(auto * o = isExportedAsOutput(c)) return o;

        std::shared_ptr<OutputProxy> res;

        if(name.empty()) res = std::make_shared<OutputProxy>(c,this);
        else res = std::make_shared<OutputProxy>(c,this, name);

        m_proxy_output.insert(res);
        return res.get();
    }

    virtual void delInputProxy(BaseConnectable * it) = 0;

    virtual void delOutputProxy(BaseConnectable * out) = 0;

    void delProxy(InputProxy * it) { delInputProxy(it->getConnectable()); }

    void delProxy(OutputProxy * out) { delOutputProxy(out->getConnectable());}

    // Iterable<core::BaseBlockAccessorInput> getInputs() const { return makeContainerIterable<BaseBlockAccessorInput>(m_exported_inputs); }

    // Iterable<core::BaseBlockAccessorOutput> getOutputs() const { return makeContainerIterable<BaseBlockAccessorOutput>(m_exported_outputs); }

    // void addInput(std::shared_ptr<core::BaseBlockAccessorInput> in) { m_exported_inputs.insert(in); }

    // void addOutput(std::shared_ptr<core::BaseBlockAccessorOutput> out) { m_exported_outputs.insert(out); }

    // void delInput(core::BaseBlockAccessorInput * in) {
    //     auto it = std::find_if(m_exported_inputs.begin(), m_exported_inputs.end(),
    //         [in](const std::shared_ptr<core::BaseBlockAccessorInput>& ptr) {
    //             return ptr.get() == in;
    //         });

    //     if (it != m_exported_inputs.end())
    //         m_exported_inputs.erase(it);
    // }

    // void delOutput(core::BaseBlockAccessorOutput * out) {
    //     auto it = std::find_if(m_exported_outputs.begin(), m_exported_outputs.end(),
    //         [out](const std::shared_ptr<core::BaseBlockAccessorOutput>& ptr) {
    //             return ptr.get() == out;
    //         });

    //     if (it != m_exported_outputs.end())
    //         m_exported_outputs.erase(it);
    // }

    static InputProxy* resolveUpInput(BaseConnectable* start,ContainerContext* target) {
        if (!start || !target) return nullptr;

        ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();

        InputProxy * current = nullptr;
        while (ctx && ctx != target) {
            if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(ctx)) {
                current = node_ctx->isExportedAsInput(start);
                if (!current) return nullptr;
                ctx = ctx->getParent();
            } else {// autorisé au root
                return current;
            }
        }

        return current;
    }

    static OutputProxy* resolveUpOutput(BaseConnectable* start,ContainerContext* target) {
        if (!start || !target) return nullptr;

        ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();

        OutputProxy * current = nullptr;
        while (ctx && ctx != target) {
            if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(ctx)) {
                current = node_ctx->isExportedAsOutput(start);
                if (!current) return nullptr;
                ctx = ctx->getParent();
            } else {// autorisé au root
                return current;
            }
        }

        return current;
    }

protected:
    std::vector<std::shared_ptr<BaseNode> > m_nodes;
    std::unordered_set<std::shared_ptr<InputProxy> >  m_proxy_input;
    std::unordered_set<std::shared_ptr<OutputProxy> >  m_proxy_output;

    std::shared_ptr<BaseNode> getNodeSptr(BaseNode * node) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it).get() == node) {
                return (*it);
            }
        }
        return NULL;
    }

};


}
