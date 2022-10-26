#pragma once

#include <ros2/flow/data/BaseData.h>
#include <ros2/flow/helper/NameDecoder.h>

namespace ros2 {

namespace flow {

template<class T>
class Data : public BaseData {
public :

    typedef T TVal;

    class InitData : public BaseData::BaseInitData {
    public:
        InitData(const T & v, const char * name, const char * help, BaseObject * o)
        : BaseInitData(name, help, o)
        , m_val(v) {}

        InitData(const char * name, const char * help, BaseObject * o)
        : BaseInitData(name, help, o)
        , m_val(T()) {}

        const T m_val;
    };

    Data()
    : BaseData()
    , m_link(NULL) {}

    Data(const InitData & init)
    : BaseData(init.m_name, init.m_help,init.m_object)
    , m_value(init.m_val)
    , m_link(NULL) {}

    virtual ~Data() {
        //the link will acce the m_value of this class so doDelInput if must be called in Data<T> class (not in BaseData)
        for (auto it=m_outputs.cbegin();it!=m_outputs.cend();it++) {
            (*it)->doDelInput(this);
        }
    }

    const std::type_info & getTypeInfo() const override {
        return typeid(T);
    }

    std::string getValueString() const override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    std::string getValueTypeString() const override {
        return helper::NameDecoder::decodeFullName(typeid(T));
    }

    bool canConnect(BaseData * in) override {
        if (! (m_option&DataOption::IN)) return false;
        if (m_link != NULL) return false;
        if (Data<T>* d  = dynamic_cast<Data<T>*>(in)) {
            if (! (d->m_option&DataOption::OUT)) return false;
            return true;
        }
        return false;
    }

    bool doAddInput(BaseData * in) override {
        if (! (m_option&DataOption::IN)) return false;
        if (m_link != NULL) return false;
        if (Data<T>* d  = dynamic_cast<Data<T>*>(in)) {
            if (! (d->m_option&DataOption::OUT)) return false;

            m_link = d;
            m_edited = true;

            return true;
        }
        return false;
    }

    bool doDelInput(BaseData * in) override {
        if (m_link == in) {
            m_value = m_link->getValue();
            m_link = NULL;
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

    virtual const T & getValue() const {
        if (m_link) return m_link->getValue();
        return m_value;
    }

    T * beginEdit() {
        if (m_link) {
            m_value = m_link->getValue();

            delInput(m_link);
            m_link = NULL;// unlink wait for another notification to relink
        }

        m_edited = true;

        return &m_value;
    }

    void endEdit() {
        notifyEndEdit();
    }

    inline std::string getLinkPath() const {
        if (m_link == NULL) return "";
        return std::string("@") + m_link->getPath();
    }

    bool isLinked() const override {
        return m_link!=NULL;
    }

protected:
    T m_value;
    Data<T> * m_link;
};

}

template<class T>
using Data=flow::Data<T>;

}
