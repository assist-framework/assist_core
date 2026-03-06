#pragma once

#include <map>
#include <cmath>
#include <functional>
#include <string>
#include <unordered_set>

namespace assist::core {

// Forward declarations
class ContainerContext;

class ContextPath;
class BaseNode;
class BlockNode;
class BaseParams;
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

class BaseBlockAccessorInput;
class BaseBlockAccessorOutput;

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
            virtual bool equals(const IteratorConcept& other) const = 0;
            virtual std::unique_ptr<IteratorConcept> clone() const = 0;
        };

        class iterator {
        public:
            iterator(std::unique_ptr<IteratorConcept> impl)
                : m_impl(std::move(impl)) {}

            // Copy constructor
            iterator(const iterator& other)
                : m_impl(other.m_impl->clone()) {}

            // Copy assignment
            iterator& operator=(const iterator& other) {
                if (this != &other) {
                    m_impl = other.m_impl->clone();
                }
                return *this;
            }

            // Move constructor / assignment
            iterator(iterator&&) noexcept = default;
            iterator& operator=(iterator&&) noexcept = default;

            iterator& operator++() {
                m_impl->increment();
                return *this;
            }

            ReturnT* operator*() const {
                return m_impl->deref();
            }

            bool operator==(const iterator& other) const {
                return m_impl->equals(*other.m_impl);
            }

            bool operator!=(const iterator& other) const {
                return !(*this == other);
            }

        private:
            std::unique_ptr<IteratorConcept> m_impl;
        };

        struct RangeConcept {
            virtual ~RangeConcept() = default;
            virtual iterator begin() const = 0;
            virtual iterator end() const = 0;
            virtual std::size_t size() const = 0;
            virtual bool empty() const = 0;

            // Add a clone function to deep-copy the range
            virtual std::unique_ptr<RangeConcept> clone() const = 0;
        };

        AnyIterable(const AnyIterable& other)
            : m_range(other.m_range->clone()) {}  // deep copy

        AnyIterable& operator=(const AnyIterable& other) {
            if (this != &other) {
                m_range = other.m_range->clone();
            }
            return *this;
        }

        AnyIterable(AnyIterable&&) noexcept = default;
        AnyIterable& operator=(AnyIterable&&) noexcept = default;

        template<typename RangeModelT>
        AnyIterable(RangeModelT model)
            : m_range(std::make_unique<RangeModelT>(std::move(model))) {}

        iterator begin() const { return m_range->begin(); }
        iterator end() const { return m_range->end(); }

        std::size_t size() const { return m_range->size(); }
        bool empty() const { return m_range->empty(); }

    private:
        std::unique_ptr<RangeConcept> m_range;
    };

    virtual AnyIterable getIterable() = 0;
    virtual ~Iterable() = default;
};

struct IdentityPtr {
    template<typename T>
    T* operator()(T* v) const { return v; }

    template<typename T>
    T* operator()(const std::shared_ptr<T>& v) const { return v.get(); }
};

template<typename ReturnT, typename Container, typename Func>
class TransformIterable : public Iterable<ReturnT> {
public:
    TransformIterable(Container& c, Func f)
        : container(c), func(f) {}

    typename Iterable<ReturnT>::AnyIterable getIterable() override {

        using AnyIterable = typename Iterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {

            Container& container;
            Func func;

            RangeModel(Container& c, Func f)
                : container(c), func(f) {}

            struct Iterator : AnyIterable::IteratorConcept {

                typename Container::iterator it;
                const Func* func;

                Iterator(typename Container::iterator i, const Func* f)
                    : it(i), func(f) {}

                void increment() override { ++it; }

                ReturnT* deref() const override {
                    return (*func)(*it); // OK même dans const
                }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    auto* o = dynamic_cast<const Iterator*>(&other);
                    return o && it == o->it;
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(it, func); // OK const
                }
            };

            typename AnyIterable::iterator begin() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(container.begin(), &func));
            }

            typename AnyIterable::iterator end() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(container.end(), &func));
            }

            std::size_t size() const override { return container.size(); }

            bool empty() const override { return container.empty(); }

            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(*this);
            }
        };

        return AnyIterable(RangeModel(container, func));
    }

private:
    Container& container;
    Func func;
};

template<typename ReturnT>
class MultiIterableImpl : public Iterable<ReturnT> {
public:
    MultiIterableImpl(std::vector<typename Iterable<ReturnT>::AnyIterable> ranges)
        : m_ranges(std::move(ranges)) {}

    typename Iterable<ReturnT>::AnyIterable getIterable() override {

        using AnyIterable = typename Iterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {

            std::vector<AnyIterable> ranges;

            RangeModel(std::vector<AnyIterable> r)
                : ranges(std::move(r)) {}

            // Clone for deep copy
            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(ranges);
            }

            struct Iterator : AnyIterable::IteratorConcept {

                size_t rangeIndex;
                std::vector<AnyIterable>* ranges;
                typename AnyIterable::iterator current;
                typename AnyIterable::iterator end;

                Iterator(size_t idx, std::vector<AnyIterable>* r)
                    : rangeIndex(idx)
                    , ranges(r)
                    , current(idx < r->size() ? (*r)[idx].begin() : typename AnyIterable::iterator(nullptr))
                    , end(idx < r->size() ? (*r)[idx].end() : typename AnyIterable::iterator(nullptr))
                {
                    advanceIfNeeded();
                }

                void advanceIfNeeded() {
                    while (rangeIndex < ranges->size() && current == end) {
                        ++rangeIndex;
                        if (rangeIndex < ranges->size()) {
                            current = (*ranges)[rangeIndex].begin();
                            end = (*ranges)[rangeIndex].end();
                        }
                    }
                }

                void increment() override {
                    ++current;
                    advanceIfNeeded();
                }

                ReturnT* deref() const override {
                    return *current;
                }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    auto* o = dynamic_cast<const Iterator*>(&other);
                    return o && rangeIndex == o->rangeIndex &&
                           (rangeIndex == ranges->size() || current == o->current);
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(*this);
                }
            };

            typename AnyIterable::iterator begin() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(0, const_cast<std::vector<AnyIterable>*>(&ranges)));
            }

            typename AnyIterable::iterator end() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(ranges.size(), const_cast<std::vector<AnyIterable>*>(&ranges)));
            }

            std::size_t size() const override {
                size_t s = 0;
                for (auto& r : ranges) s += r.size();
                return s;
            }

            bool empty() const override {
                for (auto& r : ranges)
                    if (!r.empty())
                        return false;
                return true;
            }
        };

        return AnyIterable(RangeModel(m_ranges));
    }

private:
    std::vector<typename Iterable<ReturnT>::AnyIterable> m_ranges;
};

template<typename ReturnT>
class SingleValueIterable : public Iterable<ReturnT> {
public:
    explicit SingleValueIterable(ReturnT* ptr)
        : m_ptr(ptr) {}

    typename Iterable<ReturnT>::AnyIterable getIterable() override {

        using AnyIterable = typename Iterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {

            ReturnT* ptr;

            RangeModel(ReturnT* p) : ptr(p) {}

            struct SingleIterator : AnyIterable::IteratorConcept {

                ReturnT* ptr;
                bool end;

                SingleIterator(ReturnT* p, bool e)
                    : ptr(p), end(e) {}

                void increment() override { end = true; }

                ReturnT* deref() const override { return ptr; }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    auto* o = dynamic_cast<const SingleIterator*>(&other);
                    return o && end == o->end;
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<SingleIterator>(ptr, end);
                }
            };

            typename AnyIterable::iterator begin() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<SingleIterator>(ptr, false));
            }

            typename AnyIterable::iterator end() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<SingleIterator>(ptr, true));
            }

            std::size_t size() const override {
                return ptr ? 1 : 0;
            }

            bool empty() const override {
                return ptr == nullptr;
            }

            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(*this);
            }
        };

        return AnyIterable(RangeModel(m_ptr));
    }

private:
    ReturnT* m_ptr;
};

template<typename ReturnT, typename Container, typename Func = IdentityPtr>
inline typename Iterable<ReturnT>::AnyIterable makeTransformIterable(Container& container, Func func = Func{}) {
    return TransformIterable<ReturnT, Container, Func>(container, func).getIterable();
}


// Trait pour détecter si T est iterable avec un iterator
template<typename T, typename = void>
struct is_iterable_of_ptrs : std::false_type {};

template<typename T>
struct is_iterable_of_ptrs<
    T,
    std::void_t<
        typename T::value_type,
        decltype(std::declval<T>().begin()),
        decltype(std::declval<T>().end())
    >
> : std::bool_constant<std::is_pointer_v<typename T::value_type>> {};

template<typename ReturnT, typename T>
auto toAnyIterable(T&& arg) {
    using ArgT = std::decay_t<T>;

    if constexpr (std::is_same_v<ArgT, typename Iterable<ReturnT>::AnyIterable>) {
        return std::forward<T>(arg);
    }
    else if constexpr (is_iterable_of_ptrs<ArgT>::value) {
        return makeTransformIterable<ReturnT>(arg, IdentityPtr{});
    }
    else {
        static_assert(sizeof(T) == 0, "makeMultiIterable: unsupported type");
    }
}

template<typename ReturnT, typename... Args>
inline typename Iterable<ReturnT>::AnyIterable makeMultiIterable(Args&&... args) {
    std::vector<typename Iterable<ReturnT>::AnyIterable> v;
    v.reserve(sizeof...(Args));
    (v.emplace_back(toAnyIterable<ReturnT>(std::forward<Args>(args))), ...);
    return MultiIterableImpl<ReturnT>(std::move(v)).getIterable();
}

template<typename ReturnT>
inline typename Iterable<ReturnT>::AnyIterable makeSingleIterable(ReturnT* ptr) {
    return SingleValueIterable<ReturnT>(ptr).getIterable();
}

class BaseConnectableOwner {
public:

    virtual ~BaseConnectableOwner() {}

    virtual std::string getConnectablePath(const std::string & c_name) const = 0;

    virtual core::BaseConnectable * getConnectable(const std::string & name) = 0;

    virtual ContainerContext * getContainerContext() const = 0;
};

class ParamsContainer {
    friend class BaseParams;
    friend class BaseAllocator;

protected:
    std::vector<BaseParams*> m_params;//must be declared first because it is used in the constructor of data

public:

    virtual ~ParamsContainer() {}

    virtual const std::vector<BaseParams*> & getParams() const { return m_params; }

    virtual void registerParam(BaseParams* d) {
        auto it = std::find(m_params.begin(), m_params.end(), d);
        if (it == m_params.end()) m_params.push_back(d);
    }

    void unregisterParam(BaseParams* d)      {
        auto it = std::find(m_params.begin(), m_params.end(), d);
        if (it != m_params.end()) m_params.erase(it);
    }

    BaseParams * getParam(const std::string & name);

    BaseParams * getParam(const BaseParams * p);

    void setParam(const std::string & name, const std::string & value);

    virtual std::string getPath() const { return ""; }
};

}
