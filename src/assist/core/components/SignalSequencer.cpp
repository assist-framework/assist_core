#include <assist/core/ObjectFactory.h>
#include <assist/core/components/SignalSequencer.h>

namespace assist::core {

static int DispatchClass = ObjectFactory::RegisterObject()
.add<SignalSequencer>("Dispatch an input signals to N outputs, top to bottom.");

}
