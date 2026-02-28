#pragma once

#include <map>
#include <cmath>
#include <functional>
#include <string>

namespace assist::core {

// Forward declarations
class BaseNode;
class BlockNode;
class InternalDataContainer;
class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class BaseDataSignal;
class BaseDataListInput;
class BaseConnectable;
class BaseDataOut;
class InternalDataOwner;

class BaseLinkContainer;
class ParamsContainer;

class BaseDataNode;
class BaseData;
class BaseLink;
class BaseSignalOut;
class TaskContainer;

class LocalTask;
class BaseLocalTask;

class BaseNodeContext;

class BaseSignal;
class TaskInput_BaseConnectable;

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

template<class T>
class TaskInput_OnSignal;

class Allocator {
public :

    struct Sentinelle {
        Sentinelle(const Allocator * a) {
            a->notify_delete_to_listeners();
        }
    };

    void add_delete_callback(Allocator * key,std::function<void()> f);

    void del_delete_callback(Allocator * key);

protected:
    Allocator() {}

    void notify_delete_to_listeners() const;

private:
    //must be called in the destructor of the most derived class
    virtual Sentinelle destroySentinelle() const = 0;
};

class BaseInitLink {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    BaseInitLink(const char * name, const char * help, BaseLinkContainer * o)
    : m_name(name),  m_help(help), m_owner(o) {}
};

class BaseInitSignalOut {
public:
    const char * m_name;
    const char * m_help;
    BaseLocalTask * m_owner;

    BaseInitSignalOut(const char * name, const char * help, BaseLocalTask * o)
    : m_name(name),  m_help(help), m_owner(o) {}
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
class InitLinkDefault : public BaseInitLink {
public:
    T m_value;

    InitLinkDefault(const char * name, const char * help, BaseLinkContainer * o)
        : BaseInitLink(name,help,o)
    {}
};


template<class T>
class InitParamsDefault : public BaseInitParams {
public:
    T m_value;

    InitParamsDefault(const char * name, const char * help, ParamsContainer * o)
    : BaseInitParams(name,help,o)
    {}
};

template<class T>
class InitDataOutDefault : public BaseInitDataOut {
public:
    T m_value;

    InitDataOutDefault(const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitDataOut(name,help,o)
    {}
};



template<class T>
class InitLinkValue : public BaseInitLink {
public:
    T m_value;

    InitLinkValue(const T & v, const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitLink(name,help,o)
    , m_value(v)
    {}

//    InitLinkValue(T && v, const char * name, const char * help, BaseLinkContainer * o)
//    : BaseInitLink(name,help,o)
//    , m_value(std::move(v))
//    {}
};


template<class T>
class InitParamsValue : public BaseInitParams {
public:
    T m_value;

    // Pour les lvalues
    InitParamsValue(const T& v, const char* name, const char* help, ParamsContainer* o)
    : BaseInitParams(name, help, o)
    , m_value(v)  // copie
    {}

//    InitParamsValue(T && v, const char * name, const char * help, ParamsContainer * o)
//    : BaseInitParams(name,help,o)
//    , m_value(std::move(v))
//    {}
};

template<class T>
class InitDataOutValue : public BaseInitDataOut {
public:
    T m_value;

    InitDataOutValue(const T & v, const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitDataOut(name,help,o)
    , m_value(v)
    {}

//    InitDataOutValue(T && v, const char * name, const char * help, BaseLinkContainer * o)
//    : BaseInitDataOut(name,help,o)
//    , m_value(std::move(v))
//    {}
};

class BaseInitTask {
public:
    const char * m_name;
    const char * m_help;
    TaskContainer * m_owner;

    BaseInitTask(const char * name, const char * help, TaskContainer * o)
        : m_name(name)
        , m_help(help)
        , m_owner(o) {}
};

template<class T>
class InitTask : public BaseInitTask 
{
    using BaseInitTask::m_name;
    using BaseInitTask::m_help;
public:
    T * owner;

    InitTask(const char * name, const char * help, T * o)
    : BaseInitTask(name, help, o)
    , owner(o) {}
};

template<class OWNER>
struct InitDefault {
    OWNER * owner;
    const char* name;
    const char* help;

    InitDefault(OWNER * o,const char * n, const char * h)
        : owner(o), name(n), help(h) {}

    // BaseLink
    inline operator BaseInitLink() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitDefault: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return BaseInitLink(name, help, container);
    }

    // Params
    template<class T>
    inline operator InitParamsDefault<T>() const {
        static_assert(std::is_convertible<OWNER*, ParamsContainer*>::value,
                      "InitDefault: OWNER must inherit from ParamsContainer");
        ParamsContainer* container = static_cast<ParamsContainer*>(owner);
        return InitParamsDefault<T>(name, help, container);
    }

    // LinkDefault
    template<class T>
    inline operator InitLinkDefault<T>() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitDefault: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return InitLinkDefault<T>(name, help, container);
    }

    // DataOutDefault
    template<class T>
    inline operator InitDataOutDefault<T>() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitDefault: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return InitDataOutDefault<T>(name, help, container);
    }

    // Task
    template<class T>
    inline operator InitTask<T>() const {
        static_assert(std::is_convertible<OWNER*, TaskContainer*>::value,
                      "InitDefault: OWNER must inherit from TaskContainer");
        T* container = static_cast<T*>(owner);
        return InitTask<T>(name, help, container);
    }

    // SignalOut
    inline operator BaseInitSignalOut() const {
        static_assert(std::is_convertible<OWNER*, BaseLocalTask*>::value,
                      "InitDefault: OWNER must inherit from BaseLocalTask");
        BaseLocalTask* container = static_cast<BaseLocalTask*>(owner);
        return BaseInitSignalOut(name, help, container);
    }
};

template<class OWNER,class T>
struct InitFromValue {
    OWNER * owner;
    const T & value;
    const char* name;
    const char* help;

    InitFromValue(OWNER * o,const T & val,const char * n, const char * h)
        : owner(o), value(val), name(n), help(h) {}

    inline operator InitParamsValue<T>() const {
        static_assert(std::is_convertible<OWNER*, ParamsContainer*>::value,
                      "InitFromValue: OWNER must inherit from ParamsContainer");
        ParamsContainer* container = static_cast<ParamsContainer*>(owner);
        return InitParamsValue<T>(value, name, help, container);
    }

    inline operator InitDataOutValue<T>() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitFromValue: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return InitDataOutValue<T>(value, name, help, container);
    }

    inline operator InitLinkValue<T>() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitFromValue: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return InitLinkValue<T>(value, name, help, container);
    }
};

// Helpers
template<class T>
inline InitDefault<T> make_initializer(T* obj, const char *name,const char * desc) {
    return InitDefault<T>(obj,name,desc);
}

template<class T,class VAL>
inline InitFromValue<T,VAL> make_initializer(T* obj,const VAL& val, const char *name,const char * desc) {
    return InitFromValue<T,VAL>(obj,val,name,desc);
}

#define _init(...) make_initializer(this, __VA_ARGS__)


template<typename T>
struct is_shared_ptr : std::false_type {};

template<typename T>
struct is_shared_ptr<std::shared_ptr<T>> : std::true_type {};

template<typename ReturnT>
class Iterable {
public:
    struct AnyIterable {
        struct IteratorConcept {
            virtual ~IteratorConcept() = default;
            virtual void increment() = 0;
            virtual ReturnT* deref() const = 0;
            virtual bool equals(const IteratorConcept* other) const = 0;
            virtual std::unique_ptr<IteratorConcept> clone() const = 0;
        };

        template<typename It>
        struct IteratorModel : IteratorConcept {
            std::shared_ptr<std::vector<ReturnT*>> storage;
            It it;

            IteratorModel(std::shared_ptr<std::vector<ReturnT*>> s, It i)
                : storage(std::move(s)), it(i) {}

            void increment() override { ++it; }

            ReturnT* deref() const override {
                return *it;
            }

            bool equals(const IteratorConcept* other) const override {
                auto o = static_cast<const IteratorModel*>(other);
                return it == o->it;
            }

            std::unique_ptr<IteratorConcept> clone() const override {
                return std::make_unique<IteratorModel>(storage, it);
            }
        };

        class iterator {
        public:
            iterator(std::unique_ptr<IteratorConcept> impl) : m_impl(std::move(impl)) {}
            iterator(const iterator& other) : m_impl(other.m_impl->clone()) {}

            iterator& operator++() { m_impl->increment(); return *this; }
            ReturnT* operator*() const { return m_impl->deref(); }

            bool operator==(const iterator& other) const { return m_impl->equals(other.m_impl.get()); }
            bool operator!=(const iterator& other) const { return !(*this == other); }

        private:
            std::unique_ptr<IteratorConcept> m_impl;
        };

        AnyIterable(iterator begin, iterator end) : m_begin(std::move(begin)), m_end(std::move(end)) {}
        iterator begin() { return m_begin; }
        iterator end()   { return m_end; }

    private:
        iterator m_begin;
        iterator m_end;
    };

    virtual AnyIterable getIterable() = 0;
    virtual ~Iterable() = default;

};

template<typename ReturnT, typename... Containers>
class MultiIterableImpl : public Iterable<ReturnT> {
public:
    MultiIterableImpl(Containers&... containers)
        : m_containers(containers...) {}

    typename Iterable<ReturnT>::AnyIterable getIterable() override {
        auto combined = std::make_shared<std::vector<ReturnT*>>();

        applyToEach([&](auto& container){
            for (auto& e : container) {
                if constexpr (is_shared_ptr<std::remove_reference_t<decltype(e)>>::value)
                    combined->push_back(e.get());
                else
                    combined->push_back(e);
            }
        }, m_containers);

        using AnyIterable = typename Iterable<ReturnT>::AnyIterable;
        using IteratorModel = typename AnyIterable::template IteratorModel<
            typename std::vector<ReturnT*>::iterator>;

        typename AnyIterable::iterator b(
            std::make_unique<IteratorModel>(combined, combined->begin()));

        typename AnyIterable::iterator e(
            std::make_unique<IteratorModel>(combined, combined->end()));

        return AnyIterable(std::move(b), std::move(e));
    }

private:
    std::tuple<Containers&...> m_containers;

    // helper pour appliquer une lambda à chaque élément du tuple
    template<typename F, typename Tuple, std::size_t... I>
    void applyToEachImpl(F&& f, Tuple& t, std::index_sequence<I...>) {
        (f(std::get<I>(t)), ...);
    }

    template<typename F, typename Tuple>
    void applyToEach(F&& f, Tuple& t) {
        applyToEachImpl(std::forward<F>(f), t, std::make_index_sequence<std::tuple_size<Tuple>::value>{});
    }
};

template<typename ReturnT>
class SingleValueIterable : public Iterable<ReturnT> {
public:
    explicit SingleValueIterable(ReturnT* ptr)
        : m_ptr(ptr) {}

    typename Iterable<ReturnT>::AnyIterable getIterable() override {
        using AnyIterable = typename Iterable<ReturnT>::AnyIterable;

        struct SingleIterator : AnyIterable::IteratorConcept {
            ReturnT* ptr;
            bool is_end;

            SingleIterator(ReturnT* p, bool end = false)
                : ptr(p), is_end(end) {}

            void increment() override { is_end = true; }

            ReturnT* deref() const override { return ptr; }

            bool equals(const typename AnyIterable::IteratorConcept* other) const override {
                auto o = static_cast<const SingleIterator*>(other);
                return is_end == o->is_end;
            }

            std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                return std::make_unique<SingleIterator>(ptr, is_end);
            }
        };

        typename AnyIterable::iterator b(
            std::make_unique<SingleIterator>(m_ptr, false));

        typename AnyIterable::iterator e(
            std::make_unique<SingleIterator>(m_ptr, true));

        return AnyIterable(std::move(b), std::move(e));
    }

private:
    ReturnT* m_ptr;
};

template<typename ReturnT, typename... Containers>
inline typename Iterable<ReturnT>::AnyIterable makeMultiIterable(Containers&... containers) {
    return MultiIterableImpl<ReturnT, Containers...>(containers...).getIterable();
}

template<typename ReturnT>
inline typename Iterable<ReturnT>::AnyIterable makeSingleIterable(ReturnT* ptr) {
    return SingleValueIterable<ReturnT>(ptr).getIterable();
}

class BaseConnectableOwner {
public:

    virtual ~BaseConnectableOwner() {}

    // virtual const std::string getConnectablePath(const std::string & c_name) const = 0;
};


/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class ParamsContainer : public virtual BaseConnectableOwner {
    friend class BaseData;
    friend class BaseAllocator;

private:
    std::vector<BaseDataSignal*> m_vecData;//must be declared first because it is used in the constructor of data

public:

    virtual ~ParamsContainer() {}

    inline const std::vector<BaseDataSignal*> & getParams() const { return m_vecData; }

    // wrappers pour chaque conteneur
    void registerParam(BaseDataSignal* d)        {
        auto it = std::find(m_vecData.begin(), m_vecData.end(), d);
        if (it == m_vecData.end()) m_vecData.push_back(d);
    }

    void unregisterParam(BaseDataSignal* d)      {
        auto it = std::find(m_vecData.begin(), m_vecData.end(), d);
        if (it != m_vecData.end()) m_vecData.erase(it);
    }

    BaseDataSignal * getParam(const std::string & name);

    BaseDataSignal * getParam(const BaseData * p);

    void setParam(const std::string & name, const std::string & value);

    virtual std::string getPath() const { return ""; }
};

}
