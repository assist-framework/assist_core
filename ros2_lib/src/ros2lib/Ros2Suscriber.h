#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <ros2lib/Ros2Factory.h>
#include <ros2lib/Node.h>

namespace sofa::ros2lib {

class Ros2Suscriber : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(Ros2Suscriber, sofa::core::objectmodel::BaseObject);

    class DataSuscriber : public core::objectmodel::BaseData {
    public:

        DataSuscriber(const std::string & name, const std::string & help, Ros2Suscriber * o)
        : core::objectmodel::BaseData(name,help,o) {}

        void setValue(const char * val) override {
            m_topic_name = std::string(val);
            if (m_suscriber)
                m_suscriber->setName(ros2lib::getRos2Node(),m_topic_name);
        }

        bool setLink(DDGNode * /*in*/) override { return true; }

        void delLink() override {}

        std::string toString() const override { return std::string(); }

        void endEdit() override { notifyEndEdit(); }

        std::string getValueString() const override { return m_topic_name; }

        std::string getValueTypeString() const override { return std::string(); }

        bool validParent(BaseData * /*data_link*/) override { return false; }

        const void * getValueVoidPtr() override { return NULL; }

        bool isLinked() const override { return false; }

        std::string getLinkPath() const override { return ""; }

        bool hasParent() override {
            return false;
        }

        bool isChildValid(BaseData * /*child*/) override {
            if (m_suscriber == NULL) return true;
            else return false;
        }

        virtual void delOutput(DDGNode * /*out*/) {
            m_suscriber=NULL;
        }

        virtual void addOutput(DDGNode * out) {
            if (core::objectmodel::BaseData * dout = dynamic_cast<core::objectmodel::BaseData*>(out)) {
                m_suscriber = ros2::FactoryRos2::createSuscription(ros2lib::getRos2Node(),dout,m_topic_name);
            }
        }

    private:
        std::shared_ptr<ros2::BaseSuscripter> m_suscriber;
        std::string m_topic_name;
    };

    DataSuscriber d_data;

    Ros2Suscriber()
    : d_data(DataSuscriber("suscriber", "Input to a data", this)) {}
};

}
