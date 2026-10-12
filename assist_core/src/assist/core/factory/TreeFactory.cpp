#include <assist/core/factory/TreeFactory.h>

namespace assist::core {

TreeFactoryRegistry& TreeFactoryRegistry::get() {
    static TreeFactoryRegistry registry;
    return registry;
}

} // namespace assist::core
