#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/LocalTask.h>
#include <assist/core/model/links/BaseLinks.h>
#include <assist/core/model/links/Params.h>

namespace assist::core {

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public virtual InternalDataOwner, public ParametricObject, public BaseLinkContainer {
    friend class ObjectFactory;
    friend class Context;

protected:
    std::vector<std::shared_ptr<BaseDataLinkIn> > m_links_input;
    std::vector<std::shared_ptr<BaseDataLinkOut> > m_links_output;
    std::vector<std::shared_ptr<BaseDataLinkInOut> > m_links_inoutput;
    std::vector<std::shared_ptr<BaseDataListInput> > m_links_listinput;
    std::vector<std::shared_ptr<BaseSignalIn> > m_links_signal_in;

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

    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    Params<std::string> d_name;
    Params<bool> d_printLog;

    BaseNode();

    virtual ~BaseNode() {}

    virtual void setName(const std::string & name) { d_name.setValue(name); }

    virtual const std::string & getName() const { return d_name.getValue(); }

    inline std::string getClassName() const { return m_className; }

    inline std::string getTemplateName() const { return m_templateName; }

    inline std::string getNamespaceName() const { return m_namespaceName; }

    virtual void load_object(core::helper::TreeElement::SPtr node) = 0;

    virtual void save_object(core::helper::TreeElement::SPtr node) = 0;

    virtual void init() {} //Called after the scene is completely loaded (before the view)

    size_t getId() const { return m_id; }

    size_t getGroupId() const { return m_group_id; }

    virtual void setGroup(size_t g) { m_group_id = g; }

    virtual void clearGroup() { setGroup(0); }

    virtual BaseConnectable * getConnectable(const std::string & name, const std::string & type) = 0;

    static unsigned getNbCreatedNodes();

    virtual bool canCast(const std::type_info & dst) const {
        return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),dst);
    }

    virtual void * cast(const std::type_info & dst) {
        return core::helper::AbiCast::abi_dynamic_cast(this,typeid(BaseNode),dst);
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const { return m_internalData; }

    const std::stringstream& getInternalStream() const { return stream; }


    inline BaseSignalIn::InitSignal initSignal(BaseSignalIn * /*l*/, const char * name, const char * help) {
        return typename BaseSignalIn::InitSignal(name,help,this);
    }

    inline BaseSignalOut::InitSignal initSignal(BaseSignalOut * /*l*/, const char * name, const char * help) {
        return typename BaseSignalOut::InitSignal(name,help,this);
    }

    inline typename BaseLink::InitLink initLink(BaseLink * /*l*/, const char * name, const char * help) {
        return typename BaseLink::InitLink(name,help,this);
    }

    template<class T>
    inline typename DataLinkInOut<T>::InitLinkInout initData(DataLinkInOut<T> * , const T & v, const char * name, const char * help) {
        return typename DataLinkInOut<T>::InitLinkInout(v,name,help,this);
    }

    template<class T>
    inline typename DataLinkInOut<T>::InitLinkInoutValue initData(DataLinkInOut<T> * , const char * name, const char * help) {
        return typename DataLinkInOut<T>::InitLinkInoutValue(name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParams initData(Params<T> * , const T & v, const char * name, const char * help) {
        return typename Params<T>::InitParams(v,name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParamsValue initData(Params<T> * , const char * name, const char * help) {
        return typename Params<T>::InitParamsValue(name,help,this);
    }


    const std::vector<std::shared_ptr<BaseDataLinkIn>> & getInputLinks() const { return m_links_input; }

    const std::vector<std::shared_ptr<BaseDataLinkOut>> & getOutputLinks() const { return m_links_output; }

    const std::vector<std::shared_ptr<BaseDataLinkInOut>> & getInOutputLinks() const { return m_links_inoutput; }

    const std::vector<std::shared_ptr<BaseSignalIn>> & getInputSignals() const { return m_links_signal_in; }

    const std::vector<std::shared_ptr<BaseDataListInput>> & getDataListInput() const { return m_links_listinput; }

    virtual std::weak_ptr<BaseDataLinkIn> getInputLink(const std::string & name);

    virtual std::weak_ptr<BaseDataLinkOut> getOutputLink(const std::string & name);

    virtual std::weak_ptr<BaseDataLinkInOut> getInOutputLink(const std::string & name);

    virtual std::weak_ptr<BaseSignalIn> getInputSignal(const std::string & name);

    virtual std::weak_ptr<BaseDataListInput> getDataListInput(const std::string & name);

    virtual void registerInputLink(BaseDataLinkIn * l) override;

    virtual void registerOutputLink(BaseDataLinkOut * l) override;

    virtual void registerInOutputLink(BaseDataLinkInOut * l) override;

    virtual void registerInputSignal(BaseSignalIn * l) override;

    virtual void registerListInput(BaseDataListInput * l) override;

    virtual void unregisterInputLink(BaseDataLinkIn * l) override;

    virtual void unregisterOutputLink(BaseDataLinkOut * l) override;

    virtual void unregisterInOutputLink(BaseDataLinkInOut * l) override;

    virtual void unregisterInputSignal(BaseSignalIn * l) override;

    virtual void unregisterListInput(BaseDataListInput * l) override;

protected:
    std::string m_className;
    std::string m_templateName;
    std::string m_namespaceName;
    std::stringstream stream;
    InternalDataContainer m_internalData;

    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::vector<std::shared_ptr<T> > & ctx) const {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }

private:
    size_t m_id;
    size_t m_group_id;

    virtual void setup() = 0;


};

class BaseDataNode : public BaseNode, public BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataNode> SPtr;
    typedef std::weak_ptr<BaseDataNode> WPtr;

    virtual ~BaseDataNode() {}

    virtual bool saveValue() = 0;

    virtual void setSaveValue(bool) = 0;

    const std::string & getName() const override { return BaseNode::getName(); }

    void setName(const std::string & name) override { BaseNode::setName(name); }

    size_t getId() { return BaseNode::getId(); }

};


class BaseDataSignalNode : public BaseNode, public virtual BaseDataContainer, public BaseLinkContainer {
public:
    typedef std::shared_ptr<BaseDataSignalNode> SPtr;
    typedef std::weak_ptr<BaseDataSignalNode> WPtr;

    virtual ~BaseDataSignalNode() {}

    virtual InternalDataContainer & internalData() = 0;

    virtual const std::string & getName() const = 0;

    virtual BaseSignalIn::WPtr getSignal() = 0;
};



template<bool T>
class InitParametric;


template<>
class InitParametric<false> {
public:
    template<class T>
    static void inline init(const DataEvent_Create & ,T *) {}
};

template<>
class InitParametric<true> {
public:
    template<class T>
    static void inline init(const DataEvent_Create & init,T * v) {
        if (ParametricContainer * po = dynamic_cast<ParametricContainer*>(v)) {
            //Cannot use a reference here because "setOwner" delete its pointer from the set when unregistering from the original owner, invalidating the iterator.
            const std::set<BaseParameter::SPtr>  params = po->getParams(); // the params will be unregistered. We need to copy since we have to loop on it
            for (auto it=params.cbegin();it!=params.cend();++it)
                (*it)->setOwner(init.getOwner());
        } else {
            std::cerr << "Cannot cast the data as a Parametric Container " << std::endl;
        }
    }
};

template<class T>
inline void operator<<(const DataEvent_Create & init,T & v) {
    InitParametric<std::is_base_of<ParametricContainer,T>::value>::init(init,&v);
}


}
