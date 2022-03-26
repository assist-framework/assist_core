#pragma once

#include <iostream>
#include <sstream>
#include <set>
#include <memory>
#include <map>

namespace sofa {

namespace core {

namespace objectmodel {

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

class Base {
public:
    template<class T> friend class New;

    Base()
    : sout(stream)
    , serr(stream)
    , sendl(this) {}

    static std::string decodeFullName(const std::type_info& t);

    static std::string decodeClassName(const std::type_info& t);

    static std::string decodeNamespaceName(const std::type_info& t);

    static std::string decodeTemplateName(const std::type_info& t);

    std::string getClassName() const {
        return m_className;
    }

    virtual std::string getTemplateName() const {
        return m_templateName;
    }

    virtual std::string getName() const = 0;

    static void redirectLogging(bool b);

    static bool loggingRedirected();

    class InternalStreamOut {
    public:
        InternalStreamOut(std::stringstream & s) : stream(s), m_empty(true) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            if (loggingRedirected()) std::cout << str;
            stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

        std::stringstream & stream;
        bool m_empty;
    };

    class InternalStreamErr {
    public:
        InternalStreamErr(std::stringstream & s) : stream(s), m_empty(true) {}

        template<class T>
        InternalStreamErr & operator<<(const T & str) {
            std::cerr << str;
            stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

        std::stringstream & stream;
        bool m_empty;
    };

    class InternalStreamEndl {
    public:
        InternalStreamEndl(Base * owner) : m_object(owner) {}

        friend void operator<<(InternalStreamOut & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            if (loggingRedirected()) std::cout << std::endl;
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
//            m_object->stream.seekg(0, std::ios::end);
//            int size = m_object->stream.tellg();
//            m_object->stream.seekg(0, std::ios::beg);
//            return size;
        }

        Base * m_object;
    };

    virtual void setInitialName() = 0;

    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

protected:
    std::string m_className;
    std::string m_templateName;

    std::stringstream stream;
//    std::string m_log;
};

template<class T>
class New : public T::SPtr {
    typedef typename T::SPtr SPtr;
public:
    template<class ... Args>
    New(Args&& ... args) : SPtr( new T(std::forward<Args>(args)...) ) {
        this->get()->m_className = T::decodeClassName(typeid(T));
        this->get()->m_templateName = T::decodeTemplateName(typeid(T));
        this->get()->setInitialName();
    }
};


}

}

#define SOFA_DECL_CLASS(A)

#define SOFA_ABSTRACT_CLASS(A,B) \
    typedef std::shared_ptr<A> SPtr

#define SOFA_CLASS(A,B) \
    typedef A MyType; \
    SOFA_ABSTRACT_CLASS(MyType,B)

// To specify template classes in C macro parameters, we can't write any commas, hence templates with more than 2 parameters have to use the following macros
#define SOFA_TEMPLATE(Class,P1) Class<P1>
#define SOFA_TEMPLATE2(Class,P1,P2) Class<P1,P2>
#define SOFA_TEMPLATE3(Class,P1,P2,P3) Class<P1,P2,P3>
#define SOFA_TEMPLATE4(Class,P1,P2,P3,P4) Class<P1,P2,P3,P4>


}
