#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/LocalTask.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/DataLinks.h>

namespace assist::core {

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public virtual InternalDataOwner, public ParamsContainer, public virtual DeleteNotifyer {
    friend class ObjectFactory;
    friend class Context;

//    std::string m_name;
//    std::string m_factory_name;//this is the name given at creation. It is unique and will never be changed. You can refer to this node either with the name or with this id

public:
    typedef std::shared_ptr<BaseNode> SPtr;
    typedef std::weak_ptr<BaseNode> WPtr;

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
private:
    BaseAllocator::UPtr m_allocator;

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
    : m_allocator(BaseAllocator::create([](){},//nothing to do on creation ==> we could create the sptr here and add it to the context
                                        [this](){ notify_delete_to_listeners(); }))
    , sout(this)
    , serr(this)
    , sendl(this)
    , d_name(initParams(&d_name, NodeNameParam(this), "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
    , m_internalData(this)
    {}

public:
    inline void setName(const std::string & name) {
        d_name.beginEdit().update(name);
        d_name.endEdit();
    }

    virtual const char * getName() const {
        return d_name.getValue().getName().c_str();
    }

    virtual core::BaseConnectable * getConnectable(const std::string & name) = 0;

    inline const char * getClassName() const { return m_className; }

    inline const char * getTemplateName() const { return m_templateName; }

    inline const char * getNamespaceName() const { return m_namespaceName; }

    inline const char * getDescription() const { return m_description; }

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

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;

    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::vector<std::shared_ptr<T> > & vec) const {
        for (auto it=vec.cbegin();it!=vec.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }

private:
    const char * m_className;
    const char * m_templateName;
    const char * m_namespaceName;
    const char * m_description;

    const BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
};

class BaseDataNode : public virtual BaseNode, public virtual BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataNode> SPtr;
    typedef std::weak_ptr<BaseDataNode> WPtr;

    virtual ~BaseDataNode() {}

    virtual bool saveValue() = 0;

    virtual void setSaveValue(bool) = 0;

    virtual const std::type_info& getDataTypeInfo() const = 0;

    const char * getName() const override { return BaseNode::getName(); }

    const char * getHelp() const override { return BaseNode::getDescription(); }

    virtual const std::string & getLoadedStringValue() const = 0;

    virtual void initValueString(const char * v) = 0;

    virtual bool isLocalValid() = 0;

//    void setName(const std::string & name) override { BaseNode::setName(name); }

};

}
