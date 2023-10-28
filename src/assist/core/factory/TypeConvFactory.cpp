#include <assist/core/factory/TypeConvFactory.h>

namespace assist::core {


TypeConvFactory * TypeConvFactory::getInstance() {
    static TypeConvFactory s_typeconv_instance;
    return &s_typeconv_instance;
}

}
