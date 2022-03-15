#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/DataCallback.h>

namespace sofa::ros2lib {



class Ros2Suscriber : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(Ros2Suscriber, sofa::core::objectmodel::BaseObject);

    class DataSuscribe : public core::objectmodel::BaseData {
    public:

        DataSuscribe(const std::string & name, const std::string & help, Ros2Suscriber * o)
        : core::objectmodel::BaseData(name,help,o)
        , m_suscriber(o) {}

        void setValue(const char *) override {}

        bool setLink(DDGNode * in) override {
            if (core::objectmodel::BaseData* link = dynamic_cast<core::objectmodel::BaseData*>(in)) {
                m_link = link;
                m_suscriber->createTopic(m_link);
                return true;
            }
            return false;
        }

        void delLink() override {}

        std::string toString() const override {
            return std::string();
        }

        void endEdit() override {}

        std::string getValueString() override {
            return std::string();
        }

        std::string getValueTypeString() override {
            return std::string();
        }

        bool validParent(BaseData * /*data_link*/) override {
            return true;
        }

        const void * getValueVoidPtr() override {
            return NULL;
        }

        bool isLinked() override {
            return false;
        }

        bool hasParent() override {
            return false;
        }

//        virtual void addOutput(DDGNode * out) {
//    //        out->
//    //        if (out->setLink(this)) {
////            m_output.insert(out);
//    //        }
//        }

//        virtual void delOutput(DDGNode * out) {
////            m_output.erase(out);
//    //        out->delLink();
//        }

        virtual void addOutput(DDGNode * out) {
            std::cout << "ADD OUTPUT" << std::endl;

//            if (out->setLink(this)) {
//                m_output.insert(out);
//            }
        }



    private:
        core::objectmodel::BaseData * m_link;
        Ros2Suscriber * m_suscriber;
    };

    DataSuscribe d_data;
    core::objectmodel::DataCallback c_data;

    Ros2Suscriber()
    : d_data(DataSuscribe("out", "Output to a data", this)) {
        c_data.addInput(&d_data);
        c_data.addCallback([=]() {

        });
    }

    void createTopic(core::objectmodel::BaseData * d) {
        std::cout << "IN connection : " << d->getValueTypeString() << std::endl;
    }

};

}
