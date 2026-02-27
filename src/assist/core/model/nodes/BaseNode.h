#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/links/Params.h>

namespace assist::core {

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public virtual InternalDataOwner, public virtual ParamsContainer {
    friend class ObjectFactory;
    friend class BaseNodeOwner;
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
    , m_owner(NULL)
    {}

public:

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

    virtual bool canCast(const std::type_info & dst) const {
        return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),dst);
    }

    virtual void * cast(const std::type_info & dst) {
        return core::helper::AbiCast::abi_dynamic_cast(this,typeid(BaseNode),dst);
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const { return m_internalData; }

    const std::stringstream& getInternalStream() const { return stream; }

    core::BaseConnectable * getConnectable(const std::string & name) {
        return core::BaseConnectable::GetConnectableFactory::invoke(this,name);
    }

    virtual std::string getPath() const;

    void setOwner(BaseNodeOwner * o);

    std::weak_ptr<BaseNode> getWptr();

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    BaseNodeOwner * m_owner;

    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::vector<std::shared_ptr<T> > & vec) const {
        for (auto it=vec.cbegin();it!=vec.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }

};



class BaseNodeOwner : public UniqueNameContainer {
    friend class BaseNode;
public:

    virtual std::string getPath(const std::string &) const = 0;

    const std::vector<std::shared_ptr<BaseNode>> & getNodes() const { return m_nodes; }

    BaseNode * getNode(std::string name) {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it)->getName() == name) {
                return (*it).get();
            }
        }
        return NULL;
    }

    bool nameExists(const std::string & id) const {
        for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
            if ((*it)->getName() == id) return true;
        }

        return false;
    }

    void addNode(std::shared_ptr<BaseNode> n) {
        if (n==NULL) {
            std::cerr << "Cannot add a NULL node" << std::endl;
            return;
        }

//        if (n->getName().empty()) generateName(n);
//        if (! isFreeId(n->getName())) generateName(n);
//        if (n->getName().find(".") != std::string::npos) generateName(n);

        if (n->m_owner) {
            if (n->m_owner != this) {
                auto sptr = n->m_owner->getNodeSptr(n.get());
                n->m_owner->delNode(sptr);
            }
        }

        n->m_owner = this;

        n->d_name.beginEdit().update(makeUniqueName(n->getClassName()));
        n->d_name.endEdit();

        m_nodes.push_back(n);

        notify_add(n.get());
    }

    void delNode(std::shared_ptr<BaseNode> tn) {
        notify_del(tn.get());

        m_nodes.erase(std::remove(m_nodes.begin(), m_nodes.end(), tn), m_nodes.end());
    }

protected:
    std::vector<std::shared_ptr<BaseNode> > m_nodes;

    virtual void notify_add(BaseNode *) const = 0;

    virtual void notify_del(BaseNode *) const = 0;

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
