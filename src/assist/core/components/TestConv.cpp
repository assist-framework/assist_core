#include <assist/core/components/TestConv.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

int TestConvClass = RegisterObject("TestConv")
.add_task<TestConv>();

}
