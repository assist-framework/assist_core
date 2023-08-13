#include <assist/core/components/TypeConv.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

int TypeConvClass = RegisterObject("TypeConv")
.add_task<TypeConv>();

int conv_types = TypeConvFactory::RegisterConversion("")
.add<int,std::string>(
[](void * res,void * data){

})
;
}
