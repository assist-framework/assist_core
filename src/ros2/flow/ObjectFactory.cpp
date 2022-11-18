#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

static ObjectFactory* s_instance = NULL;

ObjectFactory* ObjectFactory::getInstance() {
    if (s_instance == NULL) s_instance = new ObjectFactory();
    return s_instance;
}



}
