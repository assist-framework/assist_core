#include <assist/core/model/Base.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/FileName.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/vector.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/core/type/DataListOption.h>
#include <assist/core/type/TextFile.h>
#include <assist/core/type/RigidDeriv.h>
#include <assist/core/type/VectorGraph.h>

namespace assist::core {
    using visual_index_type = unsigned int;

int DataBoolClass = ObjectFactory::RegisterData()
    .add<bool>("Boolean data type for true/false values")
    .add<int>("Integer data type for whole numbers")
    .add<unsigned>("Unsigned integer data type for non-negative values")
    .add<double>("Double precision floating-point data type")
    .add<float>("Single precision floating-point data type")
    .add<std::string>("String data type for text")
    .add<Rigid3dTypes::Coord>("3D coordinate for rigid body in double precision")
    .add<Quatd>("Quaternion representation in double precision")
    .add<Vec2u>("2D vector of unsigned integers")
    .add<Vec2i>("2D vector of integers")
    .add<Vec2f>("2D vector of floats")
    .add<Vec2d>("2D vector of doubles")
    .add<Vec3u>("3D vector of unsigned integers")
    .add<Vec3i>("3D vector of integers")
    .add<Vec3f>("3D vector of floats")
    .add<Vec3d>("3D vector of doubles")
    .add<Vec4u>("4D vector of unsigned integers")
    .add<Vec4i>("4D vector of integers")
    .add<Vec4f>("4D vector of floats")
    .add<Vec4d>("4D vector of doubles")
    .add<Vec6f>("6D vector of floats")
    .add<Vec6d>("6D vector of doubles")
    .add<Mat3x3d>("3x3 matrix of doubles for transformations")
    .add<Mat4x4d>("4x4 matrix of doubles for transformations")
    .add<Mat6x6>("6x6 matrix of doubles for transformations")
    .add<std::vector<fixed_array<unsigned int, 3>>>("List of unsigned integer triplets, typically used for indexed geometry")
    .add<std::vector<unsigned>>("Vector of unsigned integers")
    .add<std::vector<int>>("Vector of integers")
    .add<std::vector<float>>("Vector of floats")
    .add<std::vector<double>>("Vector of doubles")
    .add<std::vector<Vec2d>>("Vector of 2D double vectors")
    .add<std::vector<Vec3u>>("Vector of 3D unsigned integer vectors")
    .add<std::vector<Vec3i>>("Vector of 3D integer vectors")
    .add<std::vector<Vec3f>>("Vector of 3D float vectors")
    .add<std::vector<Vec3d>>("Vector of 3D double vectors")
    .add<std::vector<Vec6d>>("Vector of 6D double vectors")
    .add<std::vector<Vec6f>>("Vector of 6D float vectors")
    .add<std::vector<Vec4u>>("Vector of 4D unsigned integer vectors")
    .add<std::vector<Vec4d>>("Vector of 4D double vectors")
    .add<std::vector<Vec4i>>("Vector of 4D integer vectors")
    .add<std::vector<Vec2u>>("Vector of 2D unsigned integer vectors")
    .add<std::vector<Vec2i>>("Vector of 2D integer vectors")
    .add<std::vector<Rigid3dTypes::Coord>>("Vector of 3D rigid body coordinates")
    .add<std::vector<Rigid3fTypes::Coord>>("Vector of 3D rigid body coordinates in float precision")
    .add<std::vector<RigidDeriv3d>>("Vector of 3D rigid body derivatives")
    .add<std::vector<std::vector<double>>>("Nested vector of doubles")
    .add<std::vector<std::vector<Vec3d>>>("Nested vector of 3D double vectors")
    .add<Filename>()
    .add<TextFile>()
    .add<VectorGraph>();

int conv = assist::core::TypeConvFactory::RegisterConversion("")
.add<std::vector<Rigid3d>,Rigid3d>([](const std::vector<Rigid3d> *res,Rigid3d *data){
    *data=(*res)[0];
})
.add<Rigid3d,std::vector<Rigid3d>>([](const Rigid3d *res, std::vector<Rigid3d> *data){
    data->clear();
    data->push_back(*res);
});
}
