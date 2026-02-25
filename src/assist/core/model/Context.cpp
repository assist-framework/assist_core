#include <assist/core/model/Context.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/vector.h>

namespace assist::core {

assist::core::Context * s_root = NULL;

assist::core::Context * Context::getRootContext() {
    if (s_root == NULL) s_root = new Context();
    return s_root;
}


// std::string Context::generateUniqueName(const std::string & className) {
//     static std::map<std::string, unsigned> s_factory_names;

//     unsigned id = s_factory_names[className]++;
//     std::string factory_name = className + std::to_string(id);

//     while (!assist::core::Context::getRootContext()->isFreeId(factory_name)) {
//         id = s_factory_names[className]++;
//         factory_name = className + std::to_string(id);
//     }

//     return factory_name;
// }

}
