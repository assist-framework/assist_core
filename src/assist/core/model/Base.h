#pragma once

#include <cmath>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>
#include <assist/core/model/Allocator.h>
#include <vector>
#include <memory>

namespace assist::core {

class Base {
public:
    typedef std::shared_ptr<Base> SPtr;
    typedef std::weak_ptr<Base> WPtr;

    virtual const std::type_info& getTypeInfo() const = 0;

    Base * toBase() { return this; }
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

class BaseSignalHandler {
    friend class BaseAllocator;

protected:
    std::vector<std::shared_ptr<BaseSignalOut>> m_signals_out;

public:

    virtual const char * getName() const = 0;

    virtual const std::string getPath() const { return std::string(getName()); }

    const std::vector<std::shared_ptr<BaseSignalOut>> & getOutputSignals() const { return m_signals_out; }

    inline InitSignalOut initSignal(BaseSignalOut * /*l*/, const char * name, const char * help) {
        return InitSignalOut(name,help,this);
    }
};

class BaseLinkContainer : public virtual NamedObject, public virtual BaseSignalHandler {
    friend class BaseDataContainer;
    friend class BaseAllocator;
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
    friend class BaseAllocator;

public:
    typedef std::shared_ptr<BaseConnectable> SPtr;
    typedef std::weak_ptr<BaseConnectable> WPtr;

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



protected:

    void clear_input_output() {
        auto inputs = m_inputs;
        m_inputs.clear();
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            delInput(*it);
            (*it)->delOutput(this);
            // (*it)->doDelOutput(this);
        }

        auto outputs = m_outputs;
        m_outputs.clear();

        for (auto it=outputs.cbegin();it!=outputs.cend();it++) {
            delOutput(*it);
            (*it)->delInput(this);
            // (*it)->doDelInput(this);
        }
    }

    void doAddInput(BaseConnectable*c) {
        m_inputs.insert(c);
        c->m_outputs.insert(this);
    }

    void doAddOutput(BaseConnectable*c) {
        m_outputs.insert(c);
        c->m_inputs.insert(this);
    }

    void doDelInput(BaseConnectable*c) {
        m_inputs.erase(c);
        c->m_outputs.erase(this);
    }

    void doDelOutput(BaseConnectable*c) {
        m_outputs.erase(c);
        c->m_inputs.erase(this);
    }

private:
    std::set<BaseConnectable*> m_inputs;
    std::set<BaseConnectable*> m_outputs;
};


class ConnectableInputTask : public virtual BaseConnectable {
public:

    virtual ~ConnectableInputTask() {}

};

}
