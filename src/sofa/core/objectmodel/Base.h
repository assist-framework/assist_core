#pragma once

#include <iostream>
#include <sstream>
#include <set>
#include <memory>
#include <map>

namespace sofa {

namespace core {

namespace objectmodel {

class Context;
class BaseObject;

class BaseObjectDescription {
public:
     std::string className;
     std::string templateName;
     std::map<std::string, std::string> attributes;

     void setAttribute(const std::string name, const std::string val) {
        attributes[name] = val;
     }

};

class BaseClass {
public:
    static std::string decodeTypeName(const std::type_info& t);

    static std::string decodeFullName(const std::type_info& t);

    static std::string decodeClassName(const std::type_info& t);

    static std::string decodeNamespaceName(const std::type_info& t);

    static std::string decodeTemplateName(const std::type_info& t);

    template<class T>
    static std::string defaultClassName(const T* = NULL)
    {
        return decodeClassName(typeid(T));
    }

    template<class T>
    static std::string defaultNamespaceName(const T* = NULL)
    {
        return decodeNamespaceName(typeid(T));
    }

    template<class T>
    static std::string defaultTemplateName(const T* = NULL)
    {
        return decodeTemplateName(typeid(T));
    }
};

class Listener {
public :
    virtual void notify() = 0;
};

template <class T, class Parents = void>
class TClass : public BaseClass
{
public:

    static const TClass<T, Parents>* get()
    {
        static TClass<T, Parents> *singleton = new TClass<T, Parents>;
        return singleton;
    }
};

class Base : public BaseClass {
public:
    template<class T> friend class New;

    enum class ComponentState {
        Undefined,
        Valid,
        Invalid
    };

    class InternalStreamOut {
    public:
        InternalStreamOut(std::stringstream & s) : stream(s) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            stream << str;
            return *this;
        }

        std::stringstream & stream;
    };

    class InternalStreamErr {
    public:
        InternalStreamErr(std::stringstream & s) : stream(s) {}

        template<class T>
        InternalStreamErr & operator<<(const T & str) {
            std::cerr << str;
            stream << str;
            return *this;
        }

        std::stringstream & stream;
    };

    class BaseObjectState {
    public:
        BaseObjectState(Base * owner) : m_object(owner) {
            m_componentstate = ComponentState::Valid;
        }

        BaseObjectState & operator=(ComponentState s) {
            m_componentstate = s;
            m_object->notifyListeners();
            return *this;
        }

        bool operator==(ComponentState s) {
            return m_componentstate == s;
        }

        bool isComponentStateValid() const {
            return m_componentstate == ComponentState::Valid;
        }

    private:
        ComponentState m_componentstate;
        Base * m_object;
    };

    class InternalStreamEndl {
    public:
        InternalStreamEndl(Base * owner) : m_object(owner) {}

        friend void operator<<(InternalStreamOut & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
        }

        friend void operator<<(InternalStreamErr & /*os*/, const InternalStreamEndl& endl) {
            endl.invalidateObject();
            endl.writeEndline();
            std::cerr << std::endl;
        }

        std::string getText() const {
            return m_object->stream.str();
        }

        void writeEndline() const {
            m_object->stream << std::endl;
            m_object->notifyListeners();
        }

        void invalidateObject() const {
            m_object->m_componentstate = ComponentState::Invalid;
        }

        Base * m_object;
    };

    Base()
    : sout(stream)
    , serr(stream)
    , sendl(this)
    , m_componentstate(this) {}

    void addListener(Listener * l) {
        m_listeners.insert(l);
    }

    void removeListener(Listener * l) {
        m_listeners.erase(l);
    }

    void notifyListeners() {
        for (auto it = m_listeners.begin();it != m_listeners.end();it++) (*it)->notify();
    }

    std::string getClassName() {
        return m_className;
    }

    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    BaseObjectState m_componentstate;

protected:
    std::string m_className;
    std::string m_templateName;

    std::stringstream stream;
    std::set<Listener*> m_listeners;

};

}

}

#define SOFA_DECL_CLASS(A)

#define SOFA_ABSTRACT_CLASS(A,B) \
    typedef std::shared_ptr<A> SPtr; \
    template<class TDATA> inline typename Data<TDATA>::InitData initData(Data<TDATA> * data, const TDATA v, const char * name, const char * help) { return sofa::core::objectmodel::BaseObject::initData(data,v,name,help); } \
    template<class TDATA> inline typename Data<TDATA>::InitData initData(Data<TDATA> * data, const char * name, const char * help) { return sofa::core::objectmodel::BaseObject::initData(data,name,help); } \
    using Inherit=B

#define SOFA_CLASS(A,B) \
    typedef A MyType; \
    SOFA_ABSTRACT_CLASS(MyType,B)

// To specify template classes in C macro parameters, we can't write any commas, hence templates with more than 2 parameters have to use the following macros
#define SOFA_TEMPLATE(Class,P1) Class<P1>
#define SOFA_TEMPLATE2(Class,P1,P2) Class<P1,P2>
#define SOFA_TEMPLATE3(Class,P1,P2,P3) Class<P1,P2,P3>
#define SOFA_TEMPLATE4(Class,P1,P2,P3,P4) Class<P1,P2,P3,P4>


}
