#include <assist/core/ObjectFactory.h>
#include <assist/core/components/SignalDispatch.h>

namespace assist::core {

static int DispatchClass = ObjectFactory::RegisterObject()
.add<SignalDispatch>("Dispatch an input signals to N outputs, top to bottom.");

}
