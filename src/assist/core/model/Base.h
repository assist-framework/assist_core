#pragma once

#include <set>
#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>
#include <memory>

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>

namespace assist::core {

//Forward declarations

class InternalDataContainer;
class BaseLink;
class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class BaseSignalIn;
class BaseSignalOut;
class BaseDataContainer;
class BaseDataListInput;
class BaseConnectable;
class LocalTask;
class TaskEvent;
class BaseSignalHandler;
class BaseDataOut;
class BaseConnectable;
class InternalDataOwner;

class BaseLinkContainer;
class ParamsContainer;

template<class T>
class DataLinkIn;

template<class T>
class DataLinkOut;

template<class T>
class DataLinkInOut;

template<class T>
class DataListInput;

template<class T>
class Params;

template<class T>
class DataOut;

class Base {
public:
    typedef std::shared_ptr<Base> SPtr;
    typedef std::weak_ptr<Base> WPtr;

    virtual const std::type_info& getTypeInfo() const = 0;

    Base * toBase() { return this; }
};

class DeleteNotifyer;

class DeleteListener {
public:
    virtual void notify_deleted(DeleteNotifyer *) = 0;
};

class DeleteNotifyer {
public:
    virtual ~DeleteNotifyer() {
        notify_delete_to_listeners();
    }

    inline void addListner(DeleteListener * l) { m_listeners.insert(l); }

    inline void delListner(DeleteListener * l) { m_listeners.erase(l); }

private:
    std::set<DeleteListener*> m_listeners;

protected:
    inline void notify_delete_to_listeners() {
        std::set<DeleteListener*> listeners = m_listeners;
        for (auto it=listeners.cbegin();it!=listeners.cend();it++)
            (*it)->notify_deleted(this);
        m_listeners.clear();
    }
};

class InternalDataOwner : public virtual Base {
public:
    typedef std::shared_ptr<InternalDataOwner> SPtr;
    typedef std::weak_ptr<InternalDataOwner> WPtr;

    virtual InternalDataContainer & internalData() = 0;
};

class NamedObject {
public:
    virtual const char * getName() const = 0;

};

class ConnectableIterator {
public:
    typedef std::shared_ptr<ConnectableIterator> SPtr;

    class BaseConectableContainer {
    public:
        typedef std::shared_ptr<BaseConectableContainer> SPtr;

        virtual BaseConnectable * get() = 0;

        virtual bool end() = 0;

        virtual void next() = 0;
    };

    template<class T>
    class ConectableContainerVec : public BaseConectableContainer {
    public:

        ConectableContainerVec(std::vector<std::shared_ptr<T> > & vec)
        : m_data(vec)
        , m_id(0) {}

        BaseConnectable * get() override { return m_data[m_id].get(); }

        bool end() override { return m_id>=m_data.size(); }

        void next() { m_id++; }

    private:
        std::vector<std::shared_ptr<T> > & m_data;
        unsigned m_id;
    };

    template<class T>
    class ConectableContainerSet : public BaseConectableContainer {
    public:

        ConectableContainerSet(std::set<std::shared_ptr<T> > & vec)
        : m_data(vec) {
            m_it = m_data.cbegin();
        }

        BaseConnectable * get() override { return (*m_it).get(); }

        bool end() override { return m_it == m_data.cend(); }

        void next() override { m_it++; }

    private:
        typename std::set<std::shared_ptr<T> > & m_data;
        typename std::set<std::shared_ptr<T> >::const_iterator m_it;
    };

    ConnectableIterator(std::vector<BaseConectableContainer::SPtr> c)
    : m_containers(c) {
        //Point to the first container not empty
        m_container_id=0;
        while(m_container_id<m_containers.size() && m_containers[m_container_id]->end()) {
            m_container_id++;
        }
    }

    template<class T>
    static BaseConectableContainer::SPtr create_container(std::set<std::shared_ptr<T> > & vec) {
        return BaseConectableContainer::SPtr(new ConectableContainerSet<T>(vec));
    }

    template<class T>
    static BaseConectableContainer::SPtr create_container(std::vector<std::shared_ptr<T> > & vec) {
        return BaseConectableContainer::SPtr(new ConectableContainerVec<T>(vec));
    }

    BaseConnectable * get() {
        return m_containers[m_container_id]->get();
    }

    bool end() {
        if (m_container_id>=m_containers.size()) return true;
        if (m_container_id<m_containers.size()-1) return false;
        const auto& current_container = m_containers[m_container_id];
        return current_container->end();
    }

    void next() {
        if (m_container_id>=m_containers.size()) return;

        const auto& current_container = m_containers[m_container_id];
        current_container->next();

        if (current_container->end()) {
            m_container_id++;
            while(m_container_id<m_containers.size() && m_containers[m_container_id]->end()) {
                m_container_id++;
            }
        }
    }

    const std::vector<BaseConectableContainer::SPtr> & getContainers() { return m_containers; }

private:
    std::vector<BaseConectableContainer::SPtr> m_containers;
    unsigned m_container_id;
};

class InitSignalIn {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    InitSignalIn(const char * name, const char * help, BaseLinkContainer * o)
    : m_name(name),  m_help(help), m_owner(o) {}
};

class InitSignalOut {
public:
    const char * m_name;
    const char * m_help;
    BaseSignalHandler * m_owner;

    InitSignalOut(const char * name, const char * help, BaseSignalHandler * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};

class BaseInitLink {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    BaseInitLink(const char * name, const char * help, BaseLinkContainer * o)
    : m_name(name),  m_help(help), m_owner(o) {}
};

template<class T>
class TInitLinkRef : public BaseInitLink {
public:
    T m_value;

    TInitLinkRef(const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitLink(name,help,o)
    {}
};

template<class T>
class TInitLinkVal : public BaseInitLink {
public:
    const T & m_value;

    TInitLinkVal(const T & v, const char * name, const char * help, BaseLinkContainer * o)
        : BaseInitLink(name,help,o)
        , m_value(v)
    {}
};

class BaseInitParams {
public:
    const char * m_name;
    const char * m_help;
    ParamsContainer * m_owner;

    BaseInitParams(const char * name, const char * help, ParamsContainer * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};


template<class T>
class InitParamsValue : public BaseInitParams {
public:
    const T & m_value;

    InitParamsValue(const T & v, const char * name, const char * help, ParamsContainer * o)
    : BaseInitParams(name,help,o)
    , m_value(v)
    {}
};

template<class T>
class InitParams : public BaseInitParams {
public:
    T m_value;

    InitParams(const char * name, const char * help, ParamsContainer * o)
    : BaseInitParams(name,help,o)
    {}
};

class BaseInitDataOut {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    BaseInitDataOut(const char * name, const char * help, BaseLinkContainer * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};

template<class T>
class InitDataOutValue : public BaseInitDataOut {
public:
    const T & m_value;

    InitDataOutValue(const T & v, const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitDataOut(name,help,o)
    , m_value(v)
    {}
};

template<class T>
class InitDataOut : public BaseInitDataOut {
public:
    T m_value;

    InitDataOut(const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitDataOut(name,help,o)
    {}
};

class BaseSignalHandler {
protected:
    std::set<std::shared_ptr<BaseSignalOut>> m_signals_out;

public:

    virtual const char * getName() const = 0;

    virtual const std::string getPath() const { return std::string(getName()); }

    void unregisterOutputSignal(BaseSignalOut * );

    void registerOutputSignal(std::shared_ptr<BaseSignalOut> );

    const std::set<std::shared_ptr<BaseSignalOut>> & getOutputSignals() const { return m_signals_out; }

    inline InitSignalOut initSignal(BaseSignalOut * /*l*/, const char * name, const char * help) {
        return InitSignalOut(name,help,this);
    }
};

class BaseLinkContainer : public virtual NamedObject, public virtual BaseSignalHandler {
    friend class BaseDataContainer;
protected:
    std::vector<std::shared_ptr<BaseDataOut> > m_data_out;
    std::vector<std::shared_ptr<BaseDataLinkIn> > m_links_input;
    std::vector<std::shared_ptr<BaseDataLinkOut> > m_links_output;
    std::vector<std::shared_ptr<BaseDataLinkInOut> > m_links_inoutput;
    std::vector<std::shared_ptr<BaseDataListInput> > m_links_listinput;
    std::vector<std::shared_ptr<BaseSignalIn> > m_links_signal_in;

public:

    virtual const char * getName() const = 0;

    virtual const std::string getPath() const = 0;

    virtual void notify_connection(BaseConnectable * src,BaseConnectable * dst) = 0;

    virtual void notify_disconnection(BaseConnectable * src,BaseConnectable * dst) = 0;

    const std::vector<std::shared_ptr<BaseDataOut>> & getDataOuts() const { return m_data_out; }

    const std::vector<std::shared_ptr<BaseDataLinkIn>> & getInputLinks() const { return m_links_input; }

    const std::vector<std::shared_ptr<BaseDataLinkOut>> & getOutputLinks() const { return m_links_output; }

    const std::vector<std::shared_ptr<BaseDataLinkInOut>> & getInOutputLinks() const { return m_links_inoutput; }

    const std::vector<std::shared_ptr<BaseSignalIn>> & getInputSignals() const { return m_links_signal_in; }

    const std::vector<std::shared_ptr<BaseDataListInput>> & getDataListInputs() const { return m_links_listinput; }

    ConnectableIterator::SPtr getConnectableIterator();

    void registerDataOut(std::shared_ptr<BaseDataOut> l);

    void registerInputLink(std::shared_ptr<BaseDataLinkIn> l);

    void registerOutputLink(std::shared_ptr<BaseDataLinkOut> l);

    void registerInOutputLink(std::shared_ptr<BaseDataLinkInOut> l);

    void registerInputSignal(std::shared_ptr<BaseSignalIn> l);

    void registerListInput(std::shared_ptr<BaseDataListInput> l);

    void registerOutputSignal(std::shared_ptr<BaseSignalOut> s);

    virtual void unregisterDataOut(BaseDataOut * l);

    virtual void unregisterInputLink(BaseDataLinkIn * l);

    virtual void unregisterOutputLink(BaseDataLinkOut * l);

    virtual void unregisterInOutputLink(BaseDataLinkInOut * l);

    virtual void unregisterInputSignal(BaseSignalIn * l);

    virtual void unregisterListInput(BaseDataListInput * l);

    virtual void unregisterOutputSignal(BaseSignalOut * s);

    inline InitSignalIn initSignal(BaseSignalIn * /*l*/, const char * name, const char * help) {
        return InitSignalIn(name,help,this);
    }

    inline BaseInitLink initLink(BaseLink * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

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
        return TInitLinkVal<T>(v,name,help,this);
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
    inline InitDataOutValue<T> initDataOut(DataOut<T> * , const T & v, const char * name, const char * help) {
        return InitDataOutValue<T>(v,name,help,this);
    }

    template<class T>
    inline InitDataOut<T> initDataOut(DataOut<T> * , const char * name, const char * help) {
        return InitDataOut<T>(name,help,this);
    }

    inline InitSignalOut initSignal(BaseSignalOut * /*l*/, const char * name, const char * help) {
        return InitSignalOut(name,help,this);
    }

};

///This class is a common class between BaseDataLink and TParams
///It is mainly used to install tasks on connected data
class DataTaskInstaller {
public:

    template<class EVENT>
    inline void add_task_on_event(BaseConnectable * i,LocalTask* t) { add_task_on_event(typeid(EVENT),i,t); }

    template<class EVENT>
    inline void del_task_on_event(BaseConnectable * i,LocalTask* t) { del_task_on_event(typeid(EVENT),i,t); }

    virtual void add_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) = 0;

    virtual void del_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) = 0;

};

class BaseLocalTask : public virtual NamedObject {
public:
    virtual void updateValidity() = 0;

    virtual void execute(TaskEvent * ev) = 0;

    virtual unsigned getExecId() const = 0;

    virtual unsigned long getNbExec() const = 0;
};


///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Base, public virtual DataTaskInstaller, public virtual InternalDataOwner, public virtual DeleteNotifyer {
public:

    typedef std::shared_ptr<BaseConnectable> SPtr;
    typedef std::weak_ptr<BaseConnectable> WPtr;

    virtual ~BaseConnectable() {
        notify_delete_to_listeners();
        clear_input_output();
    }

    virtual bool canAddInput(BaseConnectable * ) = 0;

    virtual bool canAddOutput(BaseConnectable * ) = 0;

    virtual void addInput(BaseConnectable * ) = 0;

    virtual void addOutput(BaseConnectable * ) = 0;

    virtual void delInput(BaseConnectable * ) = 0;

    virtual void delOutput(BaseConnectable * ) = 0;

    virtual bool hasInput() const = 0;

    virtual bool hasOutput() const = 0;

    virtual const char * getName() const = 0;

    virtual const std::string getOwnerPath() const = 0;

    virtual const char * getHelp() const = 0;

    virtual const std::set<BaseConnectable *> & getInputs() const { return m_inputs; }

    virtual const std::set<BaseConnectable *> & getOutputs() const { return m_outputs; }

    virtual unsigned getNbEvent(BaseConnectable *) const { return 0; }

    void doAddInput(BaseConnectable*c) { m_inputs.insert(c); }
    void doDelInput(BaseConnectable*c) { m_inputs.erase(c); }

    void doAddOutput(BaseConnectable*c) { m_outputs.insert(c); }
    void doDelOutput(BaseConnectable*c) { m_outputs.erase(c); }

protected:
    std::set<BaseConnectable*> m_inputs;
    std::set<BaseConnectable*> m_outputs;

    void clear_input_output() {
        auto inputs = m_inputs;
        for (auto it=inputs.cbegin();it!=inputs.cend();it++)
            (*it)->delOutput(this);

        m_inputs.clear();

        auto outputs = m_outputs;
        for (auto it=outputs.cbegin();it!=outputs.cend();it++)
            (*it)->delInput(this);

        m_outputs.clear();
    }
};


class ConnectableInputTask : public virtual BaseConnectable {
public:
    virtual ~ConnectableInputTask() {}
};


}
