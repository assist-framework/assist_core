#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/LocalTask.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/DataLinks.h>

namespace assist::core {

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public virtual InternalDataOwner, public BaseLinkContainer {
    friend class ObjectFactory;
    friend class Context;

protected:
    std::vector<std::shared_ptr<BaseParameter> > m_params;
    std::vector<std::shared_ptr<BaseDataOut> > m_data_out;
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


    inline InitSignalIn initSignal(BaseSignalIn * /*l*/, const char * name, const char * help) {
        return InitSignalIn(name,help,this);
    }

    // inline InitSignalOut initSignal(BaseSignalOut * /*l*/, const char * name, const char * help) {
    //     return InitSignalOut(name,help,this);
    // }

    // inline BaseInitLink initLink(BaseLink * /*l*/, const char * name, const char * help) {
    //     return BaseInitLink(name,help,this);
    // }

    template<class T>
    inline BaseInitLink initLink(DataLinkIn<T> * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    template<class T>
    inline BaseInitLink initLink(DataLinkOut<T> * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    template<class T>
    inline TInitLinkVal<T> initLink(DataLinkInOut<T> * /*l*/, const T & v, const char * name, const char * help) {
        return TInitLinkVal<T>(name,v,help,this);
    }

    template<class T>
    inline TInitLinkRef<T> initLink(DataLinkInOut<T> * /*l*/, const char * name, const char * help) {
        return TInitLinkRef<T>(name,help,this);
    }


    template<class T>
    inline BaseInitLink initLink(DataListInput<T> * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    template<class T>
    inline InitParamsValue<T> initParams(Params<T> * , const T & v, const char * name, const char * help) {
        return InitParamsValue<T>(v,name,help,this);
    }

    template<class T>
    inline InitParams<T> initParams(Params<T> * , const char * name, const char * help) {
        return InitParams<T>(name,help,this);
    }

    template<class T>
    inline InitDataOutValue<T> initDataOut(DataOut<T> * , const T & v, const char * name, const char * help) {
        return InitDataOutValue<T>(v,name,help,this);
    }

    template<class T>
    inline InitDataOut<T> initDataOut(DataOut<T> * , const char * name, const char * help) {
        return InitDataOut<T>(name,help,this);
    }


    const std::vector<std::shared_ptr<BaseParameter>> & getParams() const { return m_params; }

    const std::vector<std::shared_ptr<BaseDataOut>> & getDataOut() const { return m_data_out; }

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

    virtual void registerParameter(BaseParameter * l) override;

    virtual void registerDataOut(BaseDataOut * l) override;

    virtual void registerInputLink(BaseDataLinkIn * l) override;

    virtual void registerOutputLink(BaseDataLinkOut * l) override;

    virtual void registerInOutputLink(BaseDataLinkInOut * l) override;

    virtual void registerInputSignal(BaseSignalIn * l) override;

    virtual void registerListInput(BaseDataListInput * l) override;

    virtual void unregisterParameter(BaseParameter * l) override;

    virtual void unregisterDataOut(BaseDataOut * l) override;

    virtual void unregisterInputLink(BaseDataLinkIn * l) override;

    virtual void unregisterOutputLink(BaseDataLinkOut * l) override;

    virtual void unregisterInOutputLink(BaseDataLinkInOut * l) override;

    virtual void unregisterInputSignal(BaseSignalIn * l) override;

    virtual void unregisterListInput(BaseDataListInput * l) override;

    virtual BaseParameter::WPtr getParam(const std::string & name) {
        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return BaseParameter::WPtr();
    }

    virtual void setAttribute(const std::string & name, const std::string & value) {
        for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
            auto data = *it;

            if (data->getName() == name) {
                data->setValueString(value.c_str());
                return;
            }
        }
    }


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

    void notify_connection(BaseConnectable * ,BaseConnectable * ) {}

    void notify_disconnection(BaseConnectable * ,BaseConnectable * ) {}

private:
    size_t m_id;

    inline void setup() {
        m_className = core::helper::NameDecoder::decodeClassName(typeid(getTypeInfo()));
        m_templateName = core::helper::NameDecoder::decodeTemplateName(typeid(getTypeInfo()));
        m_namespaceName = core::helper::NameDecoder::decodeNamespaceName(typeid(getTypeInfo()));
        setName(m_className + std::to_string(getNbCreatedNodes()));
    }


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

};

}
