#include <assist/core/ObjectFactory.h>
#include <assist/core/factory/DataFactory.h>
#include <assist/core/factory/LinkFactory.h>
#include <assist/core/factory/TaskFactory.h>

namespace assist::core {

static std::map<size_t, ObjectFactory* > s_factories;
int task_factory = ObjectFactory::register_factory<core::TaskNode>(TaskFactory::getInstance());
int data_factory = ObjectFactory::register_factory<core::BaseDataNode>(DataFactory::getInstance());

std::map<size_t, ObjectFactory* > & ObjectFactory::getFactories() {
    return s_factories;
}

}
