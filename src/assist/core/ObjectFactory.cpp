#include <assist/core/ObjectFactory.h>

namespace assist::core {

static ObjectFactory* s_instance = NULL;

ObjectFactory* ObjectFactory::getInstance() {
    if (s_instance == NULL) s_instance = new ObjectFactory();
    return s_instance;
}



}
