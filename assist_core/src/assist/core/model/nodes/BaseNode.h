#pragma once
#include <typeindex>

#include <assist/core/model/Base.h>
#include <unordered_map>
#include <memory>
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
class BaseNode : public virtual Allocator, public virtual InternalDataOwner, public virtual ParamsContainer, public virtual BaseConnectableOwner, public virtual BaseLinkContainer {
    friend class ObjectFactoryBase;
    friend class BaseNodeContext;
    friend class ContainerContext;
    friend class RootContext;
    friend class BlockNode;

    // Must precede d_name/d_printLog in construction order: their _init()
    // calls registerParam() while BaseNode is still being constructed.
    std::unordered_map<BaseParams*, std::shared_ptr<BaseConnectableParam>> m_connectable_params;
    bool m_component_owned = false;
public:
    // Semantic category shared by derived components unless overridden.
    virtual std::type_index getCategoryType() const {
        return typeid(BaseNode);
    }

    typedef std::shared_ptr<BaseNode> SPtr;

    // Children instantiated by a block's C++ constructor are reconstructed by
    // that constructor and must not be emitted as runtime scene components.
    bool isComponentOwned() const { return m_component_owned; }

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

protected:
    BaseNode()
    : ParamsContainer()
    , sout(this)
    , serr(this)
    , sendl(this)
    , d_name(_init(NodeNameParam(this), "name", "Unique component name within its parent graph."))
    , d_printLog(_init(false, "printLog", "Also print this component's log messages to the terminal."))
    , m_context(NULL)    
    {}

public:

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~BaseNode() override {
        BaseNode::destroySentinelle();
        //this sentinelle can be called lower in the class if needed
        //The function can be cann several time
    }

    inline void setName(const std::string & name) {
        d_name.beginEdit().update(name);
        d_name.endEdit();
    }

    const char * getName() const override { return d_name.getValue().getName().c_str(); }

    virtual std::string getClassName() const { return core::helper::NameDecoder::decodeClassName(typeid(*this)); }

    virtual std::string getTemplateName() const { return core::helper::NameDecoder::decodeTemplateName(typeid(*this)); }

    virtual std::string getNamespaceName() const { return core::helper::NameDecoder::decodeNamespaceName(typeid(*this)); }

    const char * getDescription() const;

    virtual void init() {} //Called after the scene is completely loaded (before the view)

    const std::string& getInternalStream() const { return m_logs; }

    inline std::weak_ptr<BaseNode> getWptr() { return getNodeSptr(); }

    virtual Iterable<core::BaseConnectable> getConnectable() const {
        auto res = makeMultiIterable<core::BaseConnectable>();
        res.add(getConnectableParams());

        if (auto * lc = dynamic_cast<const core::BaseInterfaceContainer*>(this)) {
            res.addSingle(lc->getDataInterface());
        }

        // Every BaseNode owns its link registry; links are no longer
        // opt-in via a second explicit inheritance in each derived node.
        res.addContainer(getInputLinks());
        res.addContainer(getOutputLinks());
        res.addContainer(getInOutputLinks());
        res.addContainer(getListInputs());
        res.addContainer(getListOutputs());
        res.addContainer(getDataIn());
        res.addContainer(getDataOut());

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
        if (!p || m_connectable_params.count(p)) return;
        // The graph adapter is allocated once during _init(), and owned
        // persistently by the node rather than by Params::internalData().
        auto connector = p->create_connectable(this);
        if (connector) m_connectable_params.emplace(p, std::move(connector));
    }

    void unregisterParam(BaseParams* p) override {
        // Params<T> is normally an embedded member, so it must invalidate
        // its graph adapter before its own storage is destroyed.
        m_connectable_params.erase(p);
        ParamsContainer::unregisterParam(p);
    }

    virtual bool isChild(core::BaseConnectableOwner * o) { return o == this; }

    void setContainerContext(ContainerContext *o);

protected:
    std::string m_logs;
    ContainerContext * m_context;

    inline std::shared_ptr<BaseNode> getNodeSptr() const {
        if (m_context) return m_context->findNodeSptr(this);
        return NULL;
    }

};

// Keep link initializers compatible with nodes whose legacy subclasses also
// inherit BaseLinkContainer directly. BaseNode owns the graph-visible registry.
namespace detail {
inline BaseLinkContainer* node_link_container(BaseNode* node) {
    return static_cast<BaseLinkContainer*>(node);
}
} // namespace detail

} // namespace
