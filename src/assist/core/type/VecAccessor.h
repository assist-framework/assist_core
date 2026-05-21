#pragma once

#include <vector>
#include <typeinfo>
#include <memory>

namespace assist::core {

enum class ScalarType {
    Float,
    Double,
    Int,
    UInt,
    Long,
    ULong,
    Short,
    UShort,
    Char,
    UChar,
    Unknown
};

template<class T>
struct ScalarTypeTrait {
    static constexpr ScalarType value = ScalarType::Unknown;
};

template<>
struct ScalarTypeTrait<float> {
    static constexpr ScalarType value = ScalarType::Float;
};

template<>
struct ScalarTypeTrait<double> {
    static constexpr ScalarType value = ScalarType::Double;
};

template<>
struct ScalarTypeTrait<int> {
    static constexpr ScalarType value = ScalarType::Int;
};

template<>
struct ScalarTypeTrait<unsigned int> {
    static constexpr ScalarType value = ScalarType::UInt;
};

template<>
struct ScalarTypeTrait<long> {
    static constexpr ScalarType value = ScalarType::Long;
};

template<>
struct ScalarTypeTrait<unsigned long> {
    static constexpr ScalarType value = ScalarType::ULong;
};

class BaseReadVecAccessor {
public:

    typedef std::shared_ptr<BaseReadVecAccessor> SPtr;

    virtual ScalarType getScalarType() const = 0;

    virtual const std::type_info * getValTypeInfo() = 0;

    virtual const std::type_info * getVecTypeInfo() = 0;

};

class BaseWriteVecAccessor {
public:

    typedef std::shared_ptr<BaseWriteVecAccessor> SPtr;

    virtual ScalarType getScalarType() const = 0;

    virtual const std::type_info * getValTypeInfo() = 0;

    virtual const std::type_info * getVecTypeInfo() = 0;

};


template<class Real>
class ReadVecAccessor : public BaseReadVecAccessor {
public:

    ScalarType getScalarType() const override { return ScalarTypeTrait<Real>::value; }

    virtual const Real * data() = 0;
};

template<class Real>
class WriteVecAccessor : public BaseWriteVecAccessor {
public:

    ScalarType getScalarType() const override { return ScalarTypeTrait<Real>::value; }

    virtual Real * data() = 0;
};



template<class Real,class VecDeriv>
class TWriteVecAccessor : public WriteVecAccessor<Real> {
public:
    TWriteVecAccessor(VecDeriv * v) : m_vector(v) {}

    const std::type_info * getValTypeInfo() override { return &typeid(typename VecDeriv::value_type); }

    const std::type_info * getVecTypeInfo() override { return &typeid(VecDeriv); }

    Real * data() override { return (Real*) m_vector->data();}

private:
    VecDeriv * m_vector;
};

template<class Real,class VecDeriv>
class TReadVecAccessor : public ReadVecAccessor<Real> {
public:
    TReadVecAccessor(const VecDeriv * v) : m_vector(v) {}

    const std::type_info * getValTypeInfo() override { return &typeid(typename VecDeriv::value_type); }

    const std::type_info * getVecTypeInfo() override { return &typeid(VecDeriv); }

    const Real * data() override { return (const Real*) m_vector->data();}

private:
    const VecDeriv * m_vector;
};


}
