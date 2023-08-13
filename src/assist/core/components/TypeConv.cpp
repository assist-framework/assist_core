#include <assist/core/components/TypeConv.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

int TypeConvClass = RegisterObject("TypeConv")
.add_task<TypeConv>();

//int conv_types = TypeConvFactory::RegisterConversion("")

//.add<int,std::string>([](const int * res,std::string * data){
//    const int & r = *res;

//    *data = std::string("Je fais de la conversion !!! : ") + std::to_string(r);
//})

//.add<double,int>([](const double * res,int * data){

//})

//;
}
