#pragma once

#include <set>
#include <map>
#include <string>
#include <list>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/LocalTask.h>
#include <assist/core/helper/Cast.h>
#include <assist/core/helper/XmlLoader.h>

namespace assist::core {

//Forward declarations

class InternalDataContainer;
class ParametricContainer;

template<class T>
class Params;

class Base {
public:
    virtual const std::type_info& getTypeInfo() const = 0;

    Base * toBase() { return this; }
};


class InternalDataOwner : public virtual Base {
public:

    virtual InternalDataContainer & internalData() = 0;

};

class BaseLink;
class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class Signal;
class BaseDataLinkContainer;
class BaseDataContainer;
class BaseDataListInput;
class BaseConnectableLink;

class BaseLinkContainer  {
    friend class BaseDataContainer;

public:
    virtual const std::string & getName() const = 0;

//    virtual void notify_link(TaskEvent::UPtr& , const BaseLink * ) = 0;

    virtual size_t getId() const = 0;

    virtual void registerInputLink(BaseDataLinkIn* l) = 0;

    virtual void registerOutputLink(BaseDataLinkOut* l) = 0;

    virtual void registerInOutputLink(BaseDataLinkInOut* l) = 0;

    virtual void registerOutputData(BaseDataLinkContainer* l) = 0;

    virtual void registerSignal(Signal* l) = 0;

    virtual void registerListInput(BaseDataListInput* l) = 0;

    virtual void unregisterInputLink(BaseDataLinkIn* l) = 0;

    virtual void unregisterOutputLink(BaseDataLinkOut* l) = 0;

    virtual void unregisterInOutputLink(BaseDataLinkInOut* l) = 0;

    virtual void unregisterOutputData(BaseDataLinkContainer* l) = 0;

    virtual void unregisterSignal(Signal* l) = 0;

    virtual void unregisterListInput(BaseDataListInput* l) = 0;

    virtual void notify_connection(BaseConnectableLink *) = 0;

    virtual void notify_disconnection(BaseConnectableLink *) = 0;
};

class BaseDataContainer;

class DataDeleteListener {
public:
    virtual void notify_data_deleted(BaseDataContainer *) = 0;
};

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class BaseDataContainer : public virtual Base, public virtual InternalDataOwner, public EventListener {
    friend class LocalTask;

public:

    typedef std::shared_ptr<BaseDataContainer> SPtr;
    typedef std::weak_ptr<BaseDataContainer> WPtr;

    BaseDataContainer()
    : m_valid(false) {}

    virtual ~BaseDataContainer() {
        //It is important to notify listeners of delete AS SOON AS POSSIBLE since the data may be used in task callbacks
        notify_delete_to_listeners();
    }

    virtual const std::string & getName() const = 0;

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual const void * getValueVoid() = 0;

    virtual void * beginEditVoid() = 0;

    virtual long getNumberOfModification() const = 0;

    virtual void endEdit() = 0;

    virtual bool isValid() const { return m_valid; }

    void invalidate() {
        bool last_valid = m_valid;
        m_valid = false;
        if (last_valid) notify_event(TaskEvent_DataInvalidation::create(this));
    }

    void validate() {
        bool last_valid = m_valid;
        m_valid = true;
        if(!last_valid) notify_event(TaskEvent_DataValidation::create(this));
    }

    inline void addListner(DataDeleteListener * l) { m_listeners.insert(l); }

    inline void delListner(DataDeleteListener * l) { m_listeners.erase(l); }

    void notify_event(const TaskEvent::SPtr & ev) const {
        auto it_req = m_requirements.find(ev->getTypeInfo());
        if (it_req != m_requirements.cend()) {
            std::set<LocalTask*> tasks;

            //first we notify the requirements
            for (auto it=it_req->second.cbegin();it!=it_req->second.cend();it++) {
                tasks.insert((*it)->getTask().get());
                (*it)->notifyEvent(ev);
            }

            //now we test the validity of tasks whth a requirement changed
            for (auto it=tasks.cbegin();it!=tasks.cend();it++) {
                (*it)->updateValidity();
            }
        }

        auto it_in = m_inputs.find(ev->getTypeInfo());
        if (it_in != m_inputs.cend()) {
            for (auto it=it_in->second.cbegin();it!=it_in->second.cend();it++) {
                (*it)->notifyEvent(ev);
            }
        }

        auto it_task = m_tasks_exec.find(ev->getTypeInfo());
        if (it_task != m_tasks_exec.cend()) {
            //Warning !!! during execution of tasks
            //the following tasks may be uninstalled !
            auto it1=it_task->second.cbegin();
            while(it1 != it_task->second.cend()) {
                auto current = it1++;
                auto & task_to_execute = (*current).second;

                for (unsigned tid=0;tid<task_to_execute.size();tid++) {
                    LocalTask* task = task_to_execute[tid];
//                    if (task->acceptEvent(ev.get(),this))
                        task->execute(ev.get()); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
                }
            }
        }
    }

    void addRequirement(const std::type_info * key,TaskRequirements * r) override {
        auto & requirements = m_requirements[key];

        for (unsigned i=0;i<requirements.size();i++)
            if (requirements[i] == r) return;

        requirements.push_back(r);
    }

    void addInput(const std::type_info * key,TaskInputs * in) override {
        auto & input = m_inputs[key];

        for (unsigned i=0;i<input.size();i++)
            if (input[i] == in) return;

        input.push_back(in);
    }

    void delRequirement(const std::type_info * key,TaskRequirements * r) override {
        auto it = m_requirements.find(key);
        if (it == m_requirements.cend()) return;

        for (unsigned i=0;i<it->second.size();i++) {
            if (it->second[i] == r) {
                it->second.erase(it->second.begin()+i);
                break;
            }
        }

        if (it->second.empty()) m_requirements.erase(it);
    }

    void delInput(const std::type_info * key,TaskInputs * in) override {
        auto it = m_inputs.find(key);
        if (it == m_inputs.cend()) return;

        for (unsigned i=0;i<it->second.size();i++) {
            if (it->second[i] == in) {
                it->second.erase(it->second.begin()+i);
                break;
            }
        }

        if (it->second.empty()) m_inputs.erase(it);
    }

    void add_task_on_event(const std::type_info * event_type, TaskNode * i,LocalTask* t) {
        auto & installed_tasks = m_tasks_exec[event_type][i];

        //test if the tasks already exist
        for (unsigned i=0;i<installed_tasks.size();i++) {
            if (installed_tasks[i]==t) return;
        }

        //add the task in the correct order
        unsigned pos_id = 0;
        //search for the if where to put the task
        while (pos_id<installed_tasks.size()) {
            if (installed_tasks[pos_id]->getExecId() > t->getExecId())
                break;
            pos_id++;
        }

        //reserve space for task
        installed_tasks.push_back(NULL);

        //shift all tasks right in the vector
        //note that this loop is not executed if the task is the last one
        for (unsigned i=installed_tasks.size()-1;i>pos_id;i--) {
            installed_tasks[i]=installed_tasks[i-1];
        }

        //add the task at the correct location
        installed_tasks[pos_id] = t;
    }

    void del_task_on_event(const std::type_info * event_type, TaskNode * i,LocalTask* t) {
        auto it1 = m_tasks_exec.find(event_type);
        if (it1 == m_tasks_exec.cend()) return;

        auto it2 = it1->second.find(i);
        if (it2 == it1->second.cend()) return;

        std::vector<LocalTask*> & installed_tasks = it2->second;

        //remove the task sptr
        for (int i=installed_tasks.size()-1;i>=0;i--) {
            if (installed_tasks[i] == t) {
                installed_tasks.erase(installed_tasks.cbegin()+i);
            }
        }

        if (installed_tasks.empty())
            it1->second.erase(it2);

        if (it1->second.empty())
            m_tasks_exec.erase(it1);
    }

    const std::map<const std::type_info *, std::vector<TaskRequirements*> > & getRequirementsMap() { return m_requirements; } //event linstening for input of tasks
    const std::map<const std::type_info *, std::vector<TaskInputs*> > & getInputsMap() { return m_inputs; }
    const std::map<const std::type_info *, std::map<TaskNode*, std::vector<LocalTask*> > > & getExecMap() { return m_tasks_exec; }

protected:
    bool m_valid;
    std::set<DataDeleteListener*> m_listeners;
    std::map<const std::type_info *,std::vector<TaskInputs*> > m_inputs;
    std::map<const std::type_info *,std::vector<TaskRequirements*> > m_requirements;
    std::map<const std::type_info *, std::map<TaskNode*, std::vector<LocalTask*> > > m_tasks_exec;

    inline void notify_delete_to_listeners() {
        std::set<DataDeleteListener*> listeners = m_listeners;
        for (auto it=listeners.cbegin();it!=listeners.cend();it++)
            (*it)->notify_data_deleted(this);
    }
};

///This class is a common class between BaseDataLink and TParams
///It allows to set params and datalinks as input of tasks
class DataContainerAccessor {
public:

    template<class EVENT>
    inline void add_task_on_event(TaskNode * i,LocalTask* t) { add_task_on_event(&typeid(EVENT),i,t); }

    template<class EVENT>
    inline void del_task_on_event(TaskNode * i,LocalTask* t) { del_task_on_event(&typeid(EVENT),i,t); }

    virtual bool hasData(const BaseDataContainer * ) = 0;

private:
    virtual void add_task_on_event(const std::type_info * info, TaskNode * i,LocalTask* t) = 0;

    virtual void del_task_on_event(const std::type_info * info, TaskNode * i,LocalTask* t) = 0;

};

/// Base class to access internal parameter of a node
/// Each parameter can have internal data so it inhjerits from InternalDataContainer (used for instance to store the widget in the gui)
/// It also inherits from BaseData so that the widget factory can create the associated widget
///
class BaseParameter : virtual public BaseDataContainer, public DataContainerAccessor {
    friend class ParametricContainer;
public:
    typedef std::shared_ptr<BaseParameter> SPtr;
    typedef std::weak_ptr<BaseParameter> WPtr;

    typedef enum {
        EXPORT_IN = 1<<1,
        EXPORT_OUT = 1<<2,
        SAVE = 1<<3,
    } FlagParam;

    class BaseInitParams {
    public:
        const std::string m_name;
        const std::string m_help;
        ParametricContainer * m_owner;

        BaseInitParams(const std::string & name, const std::string & help, ParametricContainer * o)
        : m_name(name)
        , m_help(help)
        , m_owner(o) {}
    };

    BaseParameter(const BaseInitParams & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(NULL)
    , m_flag(SAVE) {
        setOwner(init.m_owner);
    }

    virtual ~BaseParameter();

    void setOwner(ParametricContainer * owner) ;

    const std::string & getName() const { return m_name; }

    std::string getHelp() const { return m_help; }

//    inline BaseDataContainer * getData() override { return this; }

    inline void addFlag(FlagParam f) { m_flag |= f; }

    inline void delFlag(FlagParam f) { m_flag &= ~f; }

    inline bool hasFlag(FlagParam f) { return m_flag & f; }

private:
    std::string m_name;
    std::string m_help;
    ParametricContainer * m_owner;
    int m_flag;
};


/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class ParametricContainer {
    friend class BaseParameter;

public:
    std::set<BaseParameter::SPtr> m_setParams;//must be declared first because it is used in the constructor of data

public:

    template<class T>
    inline typename Params<T>::InitParams initParams(Params<T> * , const T & v, const char * name, const char * help) {
        return typename Params<T>::InitParams(v,name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParams initParams(Params<T> * , const char * name, const char * help) {
        return typename Params<T>::InitParams(name,help,this);
    }

    const std::set<BaseParameter::SPtr> & getParams() const {
        return m_setParams;
    }

private:
    static void ReleaseParamDestroy(BaseParameter* p) {
        //This function does nothing when the shared pointer is deleted (which may happen when the param is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the param is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
        p->m_owner = NULL;
    }

    inline void registerParam(BaseParameter * p) {
        for (auto it=m_setParams.cbegin();it!=m_setParams.cend();it++) {
            if ((*it).get() == p) return;
        }

        m_setParams.insert(std::shared_ptr<BaseParameter>(p,ReleaseParamDestroy));
    }

    inline void unregisterParam(BaseParameter * p) {
        for (auto it=m_setParams.cbegin();it!=m_setParams.cend();it++) {
            if ((*it).get() == p) {
                m_setParams.erase(it);
                return;
            }
        }
    }
};

class ParametricObject : public ParametricContainer {
    friend class ObjectFactory;
public:

    typedef std::shared_ptr<ParametricObject> SPtr;
    typedef std::weak_ptr<ParametricObject> WPtr;

    ParametricObject() {}

    virtual ~ParametricObject() {}

//    virtual const std::string & getName() const = 0;

    virtual void setAttribute(const std::string & name, const std::string & value) {
        for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
            auto data = *it;

            if (data->getName() == name) {
                data->setValueString(value.c_str());
                return;
            }
        }
    }
};

class DataEvent_Validity {
public:
    DataEvent_Validity(const BaseDataContainer * owner) : m_owner(owner) {}

    inline const BaseDataContainer * getOwner() const { return m_owner; }

private:
    const BaseDataContainer * m_owner;
};

class DataEvent_Init {
public:
    DataEvent_Init(const BaseDataContainer * owner) : m_owner(owner) {}

    inline const BaseDataContainer * getOwner() const { return m_owner; }

private:
    const BaseDataContainer * m_owner;
};


//default function for validity test
template<class T>
inline bool operator<<(const DataEvent_Validity & dv,const T & /*val*/) {
    return dv.getOwner()->getNumberOfModification() >= 1;
}

//default function for init function i.e. after creation connections
template<class T>
inline void operator<<(const DataEvent_Init & ,const T & /*val*/) {}

/// This is the parent class once we know the contained data
/// Inherited components are Params and DataNode
/// This is necessary to get common class for widgets
template<class T>
class BaseTDataContainer : public virtual BaseDataContainer {
public:
    typedef std::shared_ptr<BaseTDataContainer<T> > SPtr;
    typedef std::weak_ptr<BaseTDataContainer<T> > WPtr;

    BaseTDataContainer()
    : m_value(T())
    , m_modifications(0) {}

    BaseTDataContainer(const T & v)
    : m_value(v)
    , m_modifications(0) {}

    virtual ~BaseTDataContainer() {
        //It is important to notify listeners of delete AS SOON AS POSSIBLE since the data may be used in task callbacks
        notify_delete_to_listeners();
    }

    inline T & beginEdit() { return m_value; }

    inline const T & getValue() const { return m_value; }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    virtual void endEdit() {
        m_modifications++;

        if (DataEvent_Validity(this) << m_value) validate();
        else invalidate();

//        bool last_valid = m_valid;
//        m_valid = DataEvent_Validity(this) << m_value;

//        if (last_valid && !m_valid)
//            notify_event(TaskEvent_DataInvalidation::create(this));
//        else if(!last_valid && m_valid)
//            notify_event(TaskEvent_DataValidation::create(this));

        notify_event(TaskEvent_Modification::create(this));
    }

    virtual long getNumberOfModification() const override final {
        return m_modifications;
    }

    const void * getValueVoid() override  { return (const void*) &m_value; }

    void * beginEditVoid() override  { return (void*) &m_value; }

    std::string getValueString() const override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    void setValueString(const char * v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        endEdit();
    }

protected:
    T m_value;
    long m_modifications;

};


/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public virtual InternalDataOwner, public ParametricObject {
    friend class ObjectFactory;

public:
    typedef std::shared_ptr<BaseNode> SPtr;
    typedef std::weak_ptr<BaseNode> WPtr;

    BaseNode() : m_id(((size_t) this)) {}

    virtual ~BaseNode() {}

    virtual void setName(const std::string & name) = 0;

    virtual const std::string & getName() const = 0;

    inline std::string getClassName() const { return m_className; }

    inline std::string getTemplateName() const { return m_templateName; }

    inline std::string getNamespaceName() const { return m_namespaceName; }

    virtual InternalDataContainer & internalData() = 0;

    inline size_t getId() const { return m_id;}

    inline void setId(size_t s) { m_id = s;}

    virtual void load_object(core::helper::TreeElement::SPtr node) = 0;

    virtual void save_object(core::helper::TreeElement::SPtr node) = 0;

    virtual bool load_connection(core::helper::TreeElement::SPtr node) = 0;

    virtual void save_connection(core::helper::TreeElement::SPtr node) = 0;

    virtual void init() {} //Called after the scene is completely loaded (before the view)

protected:
    std::string m_className;
    std::string m_templateName;
    std::string m_namespaceName;
    size_t m_id;
};

class BaseDataNode : public BaseNode, public virtual BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataNode> SPtr;
    typedef std::weak_ptr<BaseDataNode> WPtr;

    virtual ~BaseDataNode() {}

    virtual InternalDataContainer & internalData() = 0;

    virtual bool saveValue() = 0;

    virtual void setSaveValue(bool) = 0;

//    virtual bool hasWriter() const = 0;

    virtual const std::string & getName() const = 0;

    virtual BaseParameter::WPtr getParam(const std::string & name) = 0;

};

class DataEvent_Create {
public:
    DataEvent_Create(BaseDataNode * owner)
    : m_owner(owner){}

    inline BaseDataNode * getOwner() const { return m_owner; }

private:
    mutable BaseDataNode * m_owner;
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
void operator<<(const DataEvent_Create & init,T & v) {
    InitParametric<std::is_base_of<ParametricContainer,T>::value>::init(init,&v);
}

}
