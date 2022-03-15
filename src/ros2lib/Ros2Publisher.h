#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <ros2lib/Ros2Factory.h>
#include <ros2lib/Node.h>

namespace sofa::ros2lib {



class Ros2Publisher : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(Ros2Publisher, sofa::core::objectmodel::BaseObject);

    class DataPublisher : public core::objectmodel::BaseData {
    public:

        DataPublisher(const std::string & name, const std::string & help, Ros2Publisher * o)
        : core::objectmodel::BaseData(name,help,o) {}

        void setValue(const char * val) override {
            m_topic_name = std::string(val);
            if (m_publisher)
                m_publisher->setName(ros2lib::getRos2Node(),m_topic_name);
        }

        bool setLink(DDGNode * in) override {
            if (core::objectmodel::BaseData* din = dynamic_cast<core::objectmodel::BaseData*>(in)) {
                m_publisher = ros2::FactoryRos2::createPublisher(ros2lib::getRos2Node(),din,m_topic_name);
                return true;
            }

            return false;
        }

        void delLink() override {
            if (m_publisher) m_publisher.reset();
            m_publisher = NULL;
        }

        std::string toString() const override { return m_topic_name; }

        void endEdit() override { notifyEndEdit(); }

        std::string getValueString() override { return m_topic_name; }

        std::string getValueTypeString() override {  return std::string(); }

        bool validParent(BaseData * /*data_link*/) override { return m_publisher == NULL; }

        const void * getValueVoidPtr() override { return NULL; }

        bool isLinked() override { return false; }

        bool hasParent() override { return false; }

        bool isChildValid(BaseData * /*child*/) override { return false; }

        virtual void delOutput(DDGNode * /*out*/) {}

        virtual void addOutput(DDGNode * /*out*/) {}

    private:
        std::unique_ptr<ros2::BasePublisher> m_publisher;
        std::string m_topic_name;
    };

    DataPublisher d_data;

    Ros2Publisher()
    : d_data(DataPublisher("out_topic", "Output to a data", this)) {}

};

}
