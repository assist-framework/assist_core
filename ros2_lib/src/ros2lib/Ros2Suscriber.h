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
        : core::objectmodel::BaseData(name,sofa::core::objectmodel::DataOption::OUT,help,o) {}

        void setValue(const char * /*val*/) override {}

        bool acceptInput(DDGNode *) { return false; }

        void addInput(DDGNode * /*in*/) override {}

        void delInput(DDGNode * /*in*/) override {}

        std::string toString() const override { return std::string(); }

        void endEdit() override { notifyEndEdit(); }

        std::string getValueString() const override { return m_topic_name; }

        std::string getValueTypeString() const override { return std::string(); }

        bool isLinked() const override { return false; }

        std::string getLinkPath() const override { return ""; }

        bool isChildValid(BaseData * /*child*/) override {
            if (m_suscriber == NULL) return true;
            else return false;
        }

        virtual void delOutput(DDGNode * /*out*/) {
            m_suscriber=NULL;
        }

        virtual void addOutput(DDGNode * out) {
            m_suscriber = ros2::FactoryRos2::createSuscription(ros2lib::getRos2Node(),out,m_topic_name);
        }

        void setTopicName(std::string topic_name) const {
            m_topic_name = topic_name;
            if (m_suscriber)
                m_suscriber->setName(ros2lib::getRos2Node(),m_topic_name);
        }

    private:
        std::shared_ptr<ros2::BaseSuscripter> m_suscriber;
        mutable std::string m_topic_name;
    };

    DataSuscriber d_suscriber;
    sofa::core::objectmodel::DataCallback c_publisher;

    Ros2Suscriber()
    : d_suscriber(DataSuscriber("suscriber", "Input to a data", this))  {
        c_publisher.addInput(&d_name);
        c_publisher.addCallback([=]() {
            d_suscriber.setTopicName(d_name.getValue());
            d_suscriber.endEdit();
        });
    }
};

}
