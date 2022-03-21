#pragma once

#include <sofa/core/objectmodel/BaseData.h>

namespace std {
    /// Read from an input stream
    inline std::istream& operator >> ( std::istream& in, std::string & v )
    {
        while (std::getline(in, v));
        return in;
    }
}

namespace sofa {

namespace core {

namespace objectmodel {

template<class T>
class Data : public core::objectmodel::BaseData {
public :

    typedef T TVal;

    class InitData : public BaseData::BaseInitData {
    public:
        InitData(const T & v, const char * name, const char * help, core::objectmodel::BaseObject * o)
        : BaseInitData(name, help, o)
        , m_val(v)
        , owner(o) {}

        InitData(const char * name, const char * help, core::objectmodel::BaseObject * o)
        : BaseInitData(name, help, o)
        {}

        const T m_val;
        const core::objectmodel::BaseObject * owner;
    };

//    Data(const InitData & init)
//    : Data(init.m_name, init.m_val, init.m_help, init.m_object) {}

//    Data(const std::string & name, core::objectmodel::BaseObject * o)
//    : Data(name,T(),name, o) {}

//    Data(const std::string & name,const T & v,core::objectmodel::BaseObject * o)
//    : Data(name,v,name, o) {}

    Data(const InitData & init)
    : BaseData(init.m_name,init.m_help,init.m_object)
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
        return typeid(T).name();
    }

    std::string toString() const {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    bool setLink(DDGNode * in) override {
        if (Data<T>* data = dynamic_cast<Data<T>*>(in)) {
            m_link = data;
            m_linked = true;
            m_edited = true;
            setDirty();
            notifyEndEdit();
            return true;
        }
        return false;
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
        setDirty();

        return &m_value;
    }

    void endEdit() {
        notifyEndEdit();
    }

    virtual const char * getWidget() {
        return typeid(Data<T>).name();
    }

    virtual void setWidget(const char * /*widgetName*/) {}

    bool validParent(BaseData * data_link) {
        if (m_link != NULL) return false;
        return dynamic_cast<Data<T>*>(data_link);
    }

    std::string getLinkPath() const {
        return std::string("@") + m_link->getOwner()->getName() + "." + m_link->getName();
    }

    bool isLinked() const override {
        return m_linked;
    }

    bool hasParent() override {
        return m_link != NULL;
    }

    const void * getValueVoidPtr() override {
        return &getValue();
    }

    void delLink() override {
        if (m_link && m_linked) m_value = m_link->getValue();

        m_link = NULL;
        m_linked = false;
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
