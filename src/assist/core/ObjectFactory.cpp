#include <assist/core/ObjectFactory.h>
#include <assist/core/factory/DataFactory.h>
#include <assist/core/factory/TaskFactory.h>
//#include <assist/core/factory/GroupFactory.h>

namespace assist::core {

static std::map<size_t, ObjectFactory* > s_factories;
int task_factory = ObjectFactory::register_factory<core::TaskNode>(TaskFactory::getInstance());
int data_factory = ObjectFactory::register_factory<core::BaseDataNode>(DataFactory::getInstance());
//int group_factory = ObjectFactory::register_factory<core::GroupNode>(GroupFactory::getInstance());

std::map<size_t, ObjectFactory* > & ObjectFactory::getFactories() {
    return s_factories;
}

}
