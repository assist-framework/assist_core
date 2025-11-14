#include <assist/core/components/TypeConv.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

int TypeConvClass = RegisterObject()
.add_task<TypeConv>(R"(* The `TypeConv` component performs data type conversion between two
                 * types registered in the `TypeConvFactory`. It dynamically checks
                 * compatibility between the input (`d_conv_in`) and the output (`d_conv_out`),
                 * then applies the appropriate conversion function. This mechanism enables
                 * seamless adaptation of data flows within the task graph.)");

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
