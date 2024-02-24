#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/LocalTask.h>

namespace assist::core {

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class BaseDataContainer : public virtual BaseConnectable, public virtual SignalHandler, public virtual InternalDataOwner {
    friend class LocalTask;

public:
    typedef std::shared_ptr<BaseDataContainer> SPtr;
    typedef std::weak_ptr<BaseDataContainer> WPtr;

    SignalOut<TaskEvent_Modification> signal_modification;
    SignalOut<TaskEvent_DataValidation> signal_validation;
    SignalOut<TaskEvent_DataInvalidation> signal_invalidation;

    BaseDataContainer()
    : signal_modification(initSignal(&signal_modification,false, "modification","Signal event called at data modification"))
    , signal_validation(initSignal(&signal_validation,false, "validation","Signal event called at data validation"))
    , signal_invalidation(initSignal(&signal_invalidation, false, "invalidation","Signal event called at data invalidation"))
    , m_valid(false)
    {}

    virtual ~BaseDataContainer() {
        //It is important to notify listeners of delete AS SOON AS POSSIBLE since the data may be used in task callbacks
        notify_delete_to_listeners();
    }

    void add_task_on_event(const std::type_info * info, Base * i,LocalTask* t) {
        if (&typeid(TaskEvent_Modification) == info) signal_modification.add_task_on_event(info,i,t);
        else if (&typeid(TaskEvent_DataValidation) == info) signal_validation.add_task_on_event(info,i,t);
        else if (&typeid(TaskEvent_DataInvalidation) == info) signal_invalidation.add_task_on_event(info,i,t);
        else if (&typeid(TaskEvent_Any) == info)
        {
            signal_modification.add_task_on_event(info,i,t);
            signal_validation.add_task_on_event(info,i,t);
            signal_invalidation.add_task_on_event(info,i,t);
        }
        else std::cerr << "Cannot install signal " << core::helper::NameDecoder::decodeFullName(*info) << " on data" << std::endl;
    }

    operator const BaseConnectable*() const { return dynamic_cast<const BaseConnectable*>(this); }

    void del_task_on_event(const std::type_info * info, Base * i,LocalTask* t) {
        if (&typeid(TaskEvent_Modification) == info) signal_modification.del_task_on_event(info,i,t);
        else if (&typeid(TaskEvent_DataValidation) == info) signal_validation.del_task_on_event(info,i,t);
        else if (&typeid(TaskEvent_DataInvalidation) == info) signal_invalidation.del_task_on_event(info,i,t);
        else if (&typeid(TaskEvent_Any) == info)
        {
            signal_modification.del_task_on_event(info,i,t);
            signal_validation.del_task_on_event(info,i,t);
            signal_invalidation.del_task_on_event(info,i,t);
        }
        else std::cerr << "Cannot install signal " << core::helper::NameDecoder::decodeFullName(*info) << " on data" << std::endl;
    }

    virtual const std::string & getName() const = 0;

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual const void * getValueVoid() = 0;

    virtual void * beginEditVoid() = 0;

    virtual long getNumberOfModification() const = 0;

    virtual void endEdit() = 0;

    virtual bool isValid() const { return m_valid; }

    virtual const std::type_info & getDerivedTypeInfo() const { return typeid(*this); }

    void invalidate() {
        bool last_valid = m_valid;
        m_valid = false;
        if (last_valid) signal_invalidation.notify_event(this);
    }

    void validate() {
        bool last_valid = m_valid;
        m_valid = true;
        if(!last_valid) signal_validation.notify_event(this);
    }

    inline void addListner(DataDeleteListener * l) { m_listeners.insert(l); }

    inline void delListner(DataDeleteListener * l) { m_listeners.erase(l); }

protected:
    bool m_valid;
    std::set<DataDeleteListener*> m_listeners;

    inline void notify_delete_to_listeners() {
        std::set<DataDeleteListener*> listeners = m_listeners;
        for (auto it=listeners.cbegin();it!=listeners.cend();it++)
            (*it)->notify_data_deleted(this);
    }
};



/// Base class to access internal parameter of a node
/// Each parameter can have internal data so it inhjerits from InternalDataContainer (used for instance to store the widget in the gui)
/// It also inherits from BaseData so that the widget factory can create the associated widget
///
class BaseParameter : virtual public BaseDataContainer {
    friend class ParametricContainer;
public:
    typedef std::shared_ptr<BaseParameter> SPtr;
    typedef std::weak_ptr<BaseParameter> WPtr;

    typedef enum {
        EXPORT_IN = 1<<1,
        EXPORT_OUT = 1<<2,
        NO_SAVE = 1<<3,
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
    , m_flag(0) {
        setOwner(init.m_owner);
    }

    virtual ~BaseParameter();

    void setOwner(ParametricContainer * owner) ;

    const std::string & getName() const { return m_name; }

    std::string getHelp() const { return m_help; }

    inline void addFlag(FlagParam f) { m_flag |= f; }

    inline void delFlag(FlagParam f) { m_flag &= ~f; }

    inline bool hasFlag(FlagParam f) { return m_flag & f; }

    inline ParametricContainer * getOwner() const { return m_owner; }

    virtual void save(core::helper::TreeElement::SPtr component) {
        if (m_flag & NO_SAVE) return;
        if (getNumberOfModification() == 0) return;
        std::string value = getValueString();
        if (value == m_default_value) return;

        component->setAttribute(getName(), value);
    }

protected:
    std::string m_name;
    const std::string m_help;
    std::string m_default_value;
    ParametricContainer * m_owner;
    int m_flag;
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

        signal_modification.notify_event(this);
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

    virtual const std::string & getName() const = 0;

};

class DataEvent_Create {
public:
    DataEvent_Create(BaseNode * owner)
    : m_owner(owner){}

    inline BaseNode * getOwner() const { return m_owner; }

private:
    mutable BaseNode * m_owner;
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

//template<class T>
//inline std::istream& operator >> ( std::istream& in, T& ) { return in; }

//template<class T>
//inline std::ostream& operator << ( std::ostream& out, const T& ) { return out; }

}
