#include <assist/core/ObjectFactory.h>
#include <assist/core/components/SignalSequencer.h>

namespace assist::core {

static int RegisteredObject = ObjectFactory::RegisterObject()
.add<AnySignalSequencer>("Dispatch an input signals to N outputs, top to bottom.");

}
