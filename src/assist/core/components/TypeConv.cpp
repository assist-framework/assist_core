#include <assist/core/components/TypeConv.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

int TypeConvClass = RegisterObject("TypeConv")
.add_task<TypeConv>("Description of typeconv");

int conv_types = TypeConvFactory::RegisterConversion("")
.add<int,std::string>([](const int * res,std::string * data){
    const int & r = *res;
    *data = std::to_string(r);
})

.add<std::string,int>([](const std::string * res,int * data){
    std::stringstream ss(res->c_str());
    ss >> *data;
})

;

}
