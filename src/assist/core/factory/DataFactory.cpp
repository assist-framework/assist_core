#include <assist/core/factory/DataFactory.h>

namespace assist::core {

DataFactory * DataFactory::getInstance() {
    static DataFactory s_dataFactory;
    return &s_dataFactory;
}

int data_factory = ObjectFactory::register_factory<core::BaseDataNode>(DataFactory::getInstance());

}
