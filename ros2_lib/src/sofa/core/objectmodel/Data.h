#pragma once

#include <sofa/core/objectmodel/BaseData.h>



namespace sofa {

namespace core {

namespace objectmodel {

template<class T>
class Data : public core::objectmodel::BaseData {
public :

    typedef T TVal;

    class InitData : public BaseData::BaseInitData {
    public:
        InitData(const T & v, const char * name, DataOption op, const char * help, core::objectmodel::BaseObject * o)
        : BaseInitData(name, op, help, o)
        , m_val(v) {}

        InitData(const char * name, DataOption op, const char * help, core::objectmodel::BaseObject * o)
        : BaseInitData(name, op, help, o)
        , m_val(T()) {}

        const T m_val;
    };

    Data(const InitData & init)
    : BaseData(init.m_name, init.m_option, init.m_help,init.m_object)
    , m_value(init.m_val)
    , m_link(NULL)
    , m_linked(false)
    , m_edited(false) {}

    std::string getName() {
        return BaseData::m_name;
    }

    std::string getValueString() const {
        return toString();
    }

    std::string getValueTypeString() const {
        return sofa::core::objectmodel::Base::decodeClassName(typeid(T));
    }

    std::string toString() const {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    bool acceptInput(DDGNode * in) override {
        if (! (m_option&IN)) return false;
        if (m_link != NULL) return false;
        if (Data<T>* d  = dynamic_cast<Data<T>*>(in)) {
            if (! (d->m_option&OUT)) return false;
            return true;
        }
        return false;
    }

    void addInput(DDGNode * in) override {
        if (Data<T>* data = dynamic_cast<Data<T>*>(in)) {
            m_link = data;
            m_linked = true;
            m_edited = true;
            notifyEndEdit();
        }
    }

    void delInput(DDGNode * in) override {
        if (in!=m_link) return;

        if (m_link && m_linked) m_value = m_link->getValue();

        m_link = NULL;
        m_linked = false;
    }


    void setValue(const char * v) {
        std::string line(v);
        std::stringstream ss(line);
        ss >> *beginEdit();
        endEdit();
    }

    void setValue(const T & v) {
        *beginEdit() = v;
        endEdit();
    }

    const T & getValue() const {
        if (m_linked && m_link) {
            return m_link->getValue();
        }
        return m_value;
    }

    T * beginEdit() {
        if (m_linked && m_link)
            m_value = m_link->getValue();

        m_linked = false; // unlink wait for another notification to relink
        m_edited = true;

        return &m_value;
    }

    void endEdit() {
        notifyEndEdit();
    }

    std::string getLinkPath() const {
        return std::string("@") + m_link->getOwner()->getName() + "." + m_link->getName();
    }

    bool isLinked() const override {
        return m_linked;
    }

    bool isModified() const override {
        return m_edited;
    }

protected:
    T m_value;
    Data<T> * m_link;
    bool m_linked;
    bool m_edited;
};

}

}

template<class T>
using Data=sofa::core::objectmodel::Data<T>;

}
