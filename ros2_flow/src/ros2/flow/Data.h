#pragma once

#include <ros2/flow/BaseData.h>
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
    , m_edited(false)
    , m_option(DataOption::INOUT) {}

    Data(const InitData & init)
    : BaseData(init.m_name, init.m_help,init.m_object)
    , m_value(init.m_val)
    , m_link(NULL)
    , m_edited(false)
    , m_option(DataOption::INOUT) {}

    virtual ~Data() {
        disconnect();
        setOwner(NULL);
    }

    void disconnect() {
        if (isLinked()) delInput(m_link);
        auto toDelete = m_output;
        for (auto it=toDelete.begin();it!=toDelete.end();it++)
            delOutput(*it);
    }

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
        return helper::NameDecoder::decodeClassName(typeid(T));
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

    void addInput(DDGNode * in) override {
        if (!acceptInput(in)) return;

        if (Data<T>* data = dynamic_cast<Data<T>*>(in)) {
            m_link = data;
            m_edited = true;
            m_link->addOutput(this);
            notify_connect(m_link);
            notifyEndEdit();
        }
    }

    void delInput(DDGNode * in) override {
        if (m_link == in) {
            m_value = m_link->getValue();
            notify_disconnect(m_link);

            // this is important for not calling back the method through virtual pure functions
            auto link=m_link;
            m_link = NULL;

            link->delOutput(this);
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

    const T & getValue() const {
        if (m_link) return m_link->getValue();
        return m_value;
    }

    T * beginEdit() {
        if (m_link) {
            m_value = m_link->getValue();
            notify_disconnect(m_link);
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
        return std::string("@") + ownerPathName(m_link) + "." + m_link->getName();
    }

    inline std::string getPath() const {
        return ownerPath(this) + "." + this->getName();
    }

    bool isLinked() const override {
        return m_link!=NULL;
    }

    bool isModified() const override {
        return m_edited;
    }

    DataOption::DATA_OPTION getOption() {
        return m_option;
    }

    void setOption(DataOption::DATA_OPTION op) {
        m_option = op;
    }

    bool acceptOutput(DDGNode * out) override {
        if (m_output.find(out) != m_output.cend()) return false;
        return out->acceptInput(this);
    }

    void addOutput(DDGNode * out) override {
        if (m_output.find(out) != m_output.cend()) return;

        if (out->acceptInput(this)) {
            m_output.insert(out);
            out->addInput(this);
        }
    }

    void delOutput(DDGNode * out) override {
        if (m_output.find(out) == m_output.cend()) return;
        m_output.erase(out);
        out->delInput(this);
    }

    void notifyEndEdit() override {
        for(auto it=m_output.begin(); it!=m_output.end(); ++it)
            (*it)->notifyEndEdit();
    }

protected:
    T m_value;
    Data<T> * m_link;
    bool m_edited;
    DataOption::DATA_OPTION m_option;
    std::set<DDGNode *> m_output;

};

}

template<class T>
using Data=flow::Data<T>;

}
