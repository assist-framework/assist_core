#include <assist/core/factory/DataFactory.h>

namespace assist::core::factory {

static DataFactory * s_data_instance = NULL;

DataFactory* DataFactory::getInstance() {
    if (s_data_instance == NULL) s_data_instance = new DataFactory();
    return s_data_instance;
}

}
