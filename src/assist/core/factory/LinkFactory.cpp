#include <assist/core/factory/LinkFactory.h>

namespace assist::core::factory {

static LinkFactory * s_link_instance = NULL;

LinkFactory* LinkFactory::getInstance() {
    if (s_link_instance == NULL) s_link_instance = new LinkFactory();
    return s_link_instance;
}

}
