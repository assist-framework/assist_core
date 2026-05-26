#include <assist/core/model/Context.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/vector.h>

namespace assist::core {

assist::core::Context * s_root = NULL;

assist::core::Context * Context::getRootContext() {
    if (s_root == NULL) s_root = new Context();
    return s_root;
}

}
