#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <set>
#include <memory>
#include <sstream>
#include <ros2/flow/type/vector.h>
#include <functional>
#include <list>

#include <ros2/flow/model/Base.h>

namespace ros2::flow {

class BaseObject;

class DataOption {
public:

    typedef enum {
        IN = 1<<0,
        OUT = 1<<1,
        INOUT = IN|OUT,
        ADVANCED = 1<<2,
        NO_SAVE = 1<<3,
    } DATA_OPTION;

};

class BaseData : public BaseDataContainer {
public:

    template<class U> friend class Data;

    class BaseInitData {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseObject * m_object;

        BaseInitData(const std::string & name, const std::string & help, BaseObject * o)
        : m_name(name),  m_help(help), m_object(o) {}
    };

    BaseData()
    : BaseData("unnamed", "", NULL) {}

    BaseData(const BaseInitData & init)
    : BaseData(init.m_name, init.m_help, init.m_object) {}

    BaseData(const std::string & name, const std::string & help, BaseObject * o);

    virtual ~BaseData();

    virtual void setValue( const char *) = 0;

    void setValueString(const char * str) override {
        setValue(str);
    }

    virtual void endEdit() = 0;

    virtual std::string getValueString() const = 0;

    virtual std::string getLinkPath() const = 0;

    virtual bool isLinked() const = 0;

    inline const std::string & getName() const { return m_name; }

    virtual const std::type_info & getTypeInfo() const = 0;

    std::string getPath() const;

    BaseObject * getOwner() const { return m_owner; }

    DataOption::DATA_OPTION getOption() {
        return m_option;
    }

    void setOption(int op) {
        m_option = (DataOption::DATA_OPTION) op;
    }

    void addOption(DataOption::DATA_OPTION op) {
        m_option = (DataOption::DATA_OPTION) ((int) m_option | (int) op);
    }

    bool hasOption(DataOption::DATA_OPTION op) {
        return m_option & op;
    }

    void setOwner(BaseObject * owner);

    void setName(std::string name) { m_name = name; }

    virtual std::string getValueTypeString() const = 0;

    virtual void notifyEndEdit() {
        for(auto it=m_outputs.begin(); it!=m_outputs.end(); ++it)
            (*it)->notifyEndEdit();
    }

    virtual bool canConnect(BaseData * /*in*/) { return true; }

    void addInput(BaseData * in) {
        if (in == NULL) return;
        if (m_inputs.find(in) != m_inputs.cend()) return;
        if (!doAddInput(in)) return;

        m_inputs.insert(in);
        in->m_outputs.insert(this);

        notifyEndEdit();
    }

    void delInput(BaseData * in) {
        if (in == NULL) return;
        if (m_inputs.find(in) == m_inputs.cend()) return;
        if (! doDelInput(in)) return;

        m_inputs.erase(in);
        in->m_outputs.erase(this);

        notifyEndEdit();
    }

    inline void addOutput(BaseData * out) { out->addInput(this); }

    inline void delOutput(BaseData * out)  { out->delInput(this); }

    const std::set<BaseData*> & getInputs() const {
        return m_inputs;
    }

    const std::set<BaseData*> & getOutputs() const {
        return m_outputs;
    }

    bool isModified() const {
        return m_edited;
    }

    InternalDataContainer & internalData() { return m_internalData; }

protected:
    BaseObject * m_owner;
    std::string m_name;
    std::string m_help;
    DataOption::DATA_OPTION m_option;
    std::set<BaseData*> m_inputs;
    std::set<BaseData*> m_outputs;
    bool m_edited;
    InternalDataContainer m_internalData;

protected:
    virtual bool doAddInput(BaseData * ) = 0;

    virtual bool doDelInput(BaseData * ) = 0;


};

}
