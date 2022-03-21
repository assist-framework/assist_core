#pragma once

#include <rclcpp/rclcpp.hpp>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/Data.h>

namespace sofa::ros2 {

class BaseSuscripter {
public:
    virtual void setName(rclcpp::Node * node,std::string topic_name) = 0;
};

class BasePublisher {
public:
    virtual void setName(rclcpp::Node * node,std::string topic_name) = 0;

    virtual std::string getLinkPath() const = 0;

};

template<class SOFA_T,class ROS2_MSG>
static void toSofa(SOFA_T & /*d*/,const ROS2_MSG & /*msg*/) {
    msg_error("ROS2Plugin") << "in function toSofa: Types informed at template are unknown:" << typeid(ROS2_MSG).name() << "<-" << typeid(SOFA_T).name();
}


template<class SOFA_T,class ROS2_MSG>
static void fromSofa(const SOFA_T & /*d*/,ROS2_MSG & /*msg*/) {
    msg_error("ROS2Plugin") << "in function fromSofa: Types informed at template are unknown:" << typeid(ROS2_MSG).name() << "->" << typeid(SOFA_T).name();
}

class FactoryRos2 {
public:
    template<class SOFA_T, class ROS2_MSG>
    class InternalSuscriber : public BaseSuscripter {
    public:

        typedef std::function<void(SOFA_T & d,const ROS2_MSG & msg)> TO_SOFA_FUNC;

        InternalSuscriber(rclcpp::Node * node, core::objectmodel::Data<SOFA_T> * data,std::string topic_name, TO_SOFA_FUNC toSofa)
        : m_data(data)
        , m_toSofa(toSofa) {
            setName(node,topic_name);
        }

        virtual ~InternalSuscriber() {
            if (m_suscriber) m_suscriber.reset();
            m_suscriber = NULL;
        }

        void setName(rclcpp::Node * node,std::string topic_name) override {
            if (m_suscriber != NULL) m_suscriber.reset();

            try {
                m_suscriber = node->create_subscription<ROS2_MSG>(topic_name.c_str(), 1,
                [=](const std::shared_ptr<ROS2_MSG> msg){
                    m_toSofa(*m_data->beginEdit(),*(msg.get()));
                    m_data->endEdit();
                });
            } catch(const std::exception& ex) {
                std::cerr << ex.what() << std::endl;
            }
        }

    private:
        core::objectmodel::Data<SOFA_T> * m_data;
        TO_SOFA_FUNC m_toSofa;
        typename rclcpp::Subscription<ROS2_MSG>::SharedPtr m_suscriber;
    };

    template<class SOFA_T, class ROS2_MSG>
    class InternalPublisher : public BasePublisher {
    public:

        typedef std::function<void(const SOFA_T & d,ROS2_MSG & msg)> FROM_SOFA_FUNC;

        InternalPublisher(rclcpp::Node * node, core::objectmodel::Data<SOFA_T> * data, std::string topic_name, FROM_SOFA_FUNC fromSofa)
        : m_data(data)
        , m_fromSofa(fromSofa) {
            setName(node,topic_name);
            c_callback.addInput(data);
            c_callback.addCallback(std::bind(&InternalPublisher::doCallback,this));
        }

        virtual ~InternalPublisher() {
            if (m_publisher) m_publisher.reset();
            m_publisher = NULL;
        }

        void doCallback() {
            if (m_publisher==NULL) return;

            ROS2_MSG msg;
            m_fromSofa(m_data->getValue(),msg);
            m_publisher->publish(msg);
        }

        void setName(rclcpp::Node * node,std::string topic_name) override {
            if (m_publisher != NULL) m_publisher.reset();
            try {
                m_publisher = node->create_publisher<ROS2_MSG>(topic_name.c_str(), 1);
            } catch(const std::exception& ex) {
                std::cerr << ex.what() << std::endl;
            }
        }

        std::string getLinkPath() const override {
            return std::string("@") + m_data->getOwner()->getName() + "." + m_data->getName();
        }

    private:
        core::objectmodel::Data<SOFA_T> * m_data;
        FROM_SOFA_FUNC m_fromSofa;
        core::objectmodel::DataCallback c_callback;
        typename rclcpp::Publisher<ROS2_MSG>::SharedPtr m_publisher;
    };


    class BaseCreator {
    public:
        virtual bool canCreate(core::objectmodel::BaseData *) = 0;

        virtual std::shared_ptr<BaseSuscripter> createSuscription(rclcpp::Node * node,core::objectmodel::BaseData *, std::string) = 0;

        virtual std::shared_ptr<BasePublisher> createPublisher(rclcpp::Node * node,core::objectmodel::BaseData *, std::string) = 0;
    };

    template<class SOFA_T,class ROS2_MSG>
    class Creator : public BaseCreator {
    public:
        typedef typename InternalSuscriber<SOFA_T,ROS2_MSG>::TO_SOFA_FUNC TO_SOFA_FUNC;
        typedef typename InternalPublisher<SOFA_T,ROS2_MSG>::FROM_SOFA_FUNC FROM_SOFA_FUNC;

        Creator(TO_SOFA_FUNC to,FROM_SOFA_FUNC from)
        : m_to(to)
        , m_from(from) {}

        bool canCreate(core::objectmodel::BaseData * d) override {
            return dynamic_cast<core::objectmodel::Data<SOFA_T>*>(d) != NULL;
        }

        std::shared_ptr<BaseSuscripter> createSuscription(rclcpp::Node * node,core::objectmodel::BaseData * d, std::string topic_name) override {
            core::objectmodel::Data<SOFA_T>* cast_data = dynamic_cast<core::objectmodel::Data<SOFA_T>*>(d);
            return std::shared_ptr<BaseSuscripter>(new InternalSuscriber<SOFA_T,ROS2_MSG>(node,cast_data,topic_name,m_to));
        }

        std::shared_ptr<BasePublisher> createPublisher(rclcpp::Node * node,core::objectmodel::BaseData * d, std::string topic_name) override {
            core::objectmodel::Data<SOFA_T>* cast_data = dynamic_cast<core::objectmodel::Data<SOFA_T>*>(d);
            return std::shared_ptr<BasePublisher>(new InternalPublisher<SOFA_T,ROS2_MSG>(node,cast_data,topic_name,m_from));
        }

    private:
        TO_SOFA_FUNC m_to;
        FROM_SOFA_FUNC m_from;
    };

    static FactoryRos2 * getFactory();

    class RegisterClass {
    public:
        template<class SOFA_T,class ROS2_MSG>
        static RegisterClass add() {
            getFactory()->m_creators.push_back(std::shared_ptr<BaseCreator>(new Creator<SOFA_T,ROS2_MSG>(
                &toSofa<SOFA_T,ROS2_MSG>,
                &fromSofa<SOFA_T,ROS2_MSG>)));

            return RegisterClass();
        }

        operator int() { return 0; }
    };

    static std::shared_ptr<BaseSuscripter> createSuscription(rclcpp::Node * node,core::objectmodel::BaseData * d, std::string topic_name) {
        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {

            if (getFactory()->m_creators[i]->canCreate(d)) {
                return getFactory()->m_creators[i]->createSuscription(node,d,topic_name);
            }
        }

        std::cerr << "Cannot create suscription " << d->getValueTypeString() << " is not registered in the ros2 factory !!! " << std::endl;
        return NULL;
    }

    static std::shared_ptr<BasePublisher> createPublisher(rclcpp::Node * node,core::objectmodel::BaseData * d, std::string topic_name) {
        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
            if (getFactory()->m_creators[i]->canCreate(d)) {
                return getFactory()->m_creators[i]->createPublisher(node,d,topic_name);
            }
        }

        std::cerr << "Cannot create publisher " << d->getValueTypeString() << " is not registered in the ros2 factory !!! " << std::endl;
        return NULL;
    }

private:
    std::vector<std::shared_ptr<BaseCreator> > m_creators;

    FactoryRos2() {}
};

}
