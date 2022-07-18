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
    : m_link(NULL)
    , m_edited(false) {}

    Data(const InitData & init)
    : BaseData(init.m_name, init.m_help,init.m_object)
    , m_value(init.m_val)
    , m_link(NULL)
    , m_edited(false)
    , m_local(true) {}

    virtual ~Data() {
        disconnect();
        setOwner(NULL);
    }

//    void disconnect() {
//        if (isLinked()) delInput(m_link);
//        auto toDelete = m_output;
//        for (auto it=toDelete.begin();it!=toDelete.end();it++)
//            delOutput(*it);
//    }

    std::string getName() const {
        return m_name;
    }

    void setName(const char * name) {
        m_name = name;
    }

    std::string getValueString() const {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    std::string getValueTypeString() const {
        return helper::NameDecoder::decodeFullName(typeid(T));
    }

    bool acceptInput(DDGNode * in) override {
        if (! (m_option&DataOption::IN)) return false;
        if (m_link != NULL) return false;
        if (Data<T>* d  = dynamic_cast<Data<T>*>(in)) {
            if (! (d->m_option&DataOption::OUT)) return false;
            return true;
        }
        return false;
    }

    void notify_addInput(DDGNode * in) override {
        if (Data<T>* data = dynamic_cast<Data<T>*>(in)) {
            m_link = data;
            m_edited = true;
            notify_connect(m_link);
            notifyEndEdit();
        }
    }

    void notify_addOutput(DDGNode * in) override {
        if (BaseData* din = dynamic_cast<BaseData*>(in))
            din->notify_connect(this);
    }

    void notify_delOutput(DDGNode * in) override {
        if (BaseData* din = dynamic_cast<BaseData*>(in)) {
            din->notify_disconnect(this);
        }
    }

    void notify_delInput(DDGNode * in) override {
        if (m_link == in) {
            m_value = m_link->getValue();
            notify_disconnect(m_link);
            m_link = NULL;
        }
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
        if (m_link) {
            if (m_local) return m_value;
            else return m_link->getValue();
        }

        return m_value;
    }

    T * beginEdit() {
        if (m_link) {
            m_value = m_link->getValue();

            if (m_option&DataOption::NO_DISCONNECT_ON_EDIT) m_local = true;
            else {
                delInput(m_link);
                m_link = NULL;// unlink wait for another notification to relink
            }
        }

        m_edited = true;

        return &m_value;
    }

    void endEdit() {
        notifyEndEdit();
    }

    void notifyEndEdit() override {
        m_local = false;
        BaseData::notifyEndEdit();
    }

    inline std::string getLinkPath() const {
        if (m_link == NULL) return "";
        return std::string("@") + m_link->getPath();
    }

    bool isLinked() const override {
        return m_link!=NULL;
    }

    bool isModified() const override {
        return m_edited;
    }

    bool acceptOutput(DDGNode * /*out*/) override {
        //if (m_output.find(out) != m_output.cend()) return false;
        //return out->acceptInput(this);
        return true;
    }



protected:
    T m_value;
    Data<T> * m_link;
    bool m_edited;
    bool m_local;
};

}

template<class T>
using Data=flow::Data<T>;

}
