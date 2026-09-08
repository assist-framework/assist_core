#pragma once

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

    //size of the vec
    virtual unsigned size() const = 0;

    //size of each value (vec3=6 double=1...)
    virtual unsigned value_size() const = 0;

    //size in char
    virtual unsigned raw_size() const = 0;

    virtual const void * raw_data(unsigned e = 0) const = 0;

    virtual const std::type_info * getValTypeInfo() const = 0;

    virtual const std::type_info * getVecTypeInfo() const = 0;

    //notify we will read the values
    virtual void update() = 0;

    //get element eid, at coord cid
    virtual double read(unsigned eid,unsigned cid) const = 0;
};

class BaseWriteVecAccessor {
public:

    typedef std::shared_ptr<BaseWriteVecAccessor> SPtr;

    virtual ScalarType getScalarType() const = 0;

    //size of the vec
    virtual unsigned size() const = 0;

    //size of each value (vec3=6 double=1...)
    virtual unsigned value_size() const = 0;

    //size in char
    virtual unsigned raw_size() const = 0;

    virtual void * raw_data(unsigned e = 0) const = 0;

    virtual const std::type_info * getValTypeInfo() const = 0;

    virtual const std::type_info * getVecTypeInfo() const = 0;

    //notify we will read the values
    virtual void update() = 0;

    //get element eid, at coord cid
    virtual void write(unsigned eid,unsigned cid, double value) = 0;

};


template<class Real>
class ReadVecAccessor : public BaseReadVecAccessor {
public:

    ScalarType getScalarType() const override { return ScalarTypeTrait<Real>::value; }

    virtual const Real * data() const = 0;

    virtual const Real * get(unsigned i) const = 0;

    const void * raw_data(unsigned i = 0) const override { return get(i); }

    double read(unsigned eid,unsigned cid) const override { return get(eid)[cid]; }
};

template<class Real>
class WriteVecAccessor : public BaseWriteVecAccessor {
public:

    ScalarType getScalarType() const override { return ScalarTypeTrait<Real>::value; }

    virtual Real * data() const = 0;

    virtual Real * get(unsigned i) const = 0;

    void * raw_data(unsigned i = 0) const override { return get(i); }

    void write(unsigned eid,unsigned cid, double value) override { get(eid)[cid] = value; }
};

template<class Real,class VecDeriv>
class TReadVecAccessor : public ReadVecAccessor<Real> {
public:
    TReadVecAccessor(const VecDeriv * v) : m_vector(v) {}

    virtual ~TReadVecAccessor() {}

    unsigned size() const override { return m_vector->size(); }

    const std::type_info * getValTypeInfo() const override { return &typeid(typename VecDeriv::value_type); }

    const std::type_info * getVecTypeInfo() const override { return &typeid(VecDeriv); }

    unsigned value_size() const override { return sizeof(typename VecDeriv::value_type) / sizeof(Real); }

    const Real * data() const override { return (const Real*) m_vector->data();}

    const Real * get(unsigned i) const override { return (const Real*) &(*m_vector)[i]; }

    unsigned raw_size() const override { return m_vector->size() * sizeof(typename VecDeriv::value_type); }

    void update() override {}

private:
    const VecDeriv * m_vector;
};

template<class Real,class VecDeriv>
class TWriteVecAccessor : public WriteVecAccessor<Real> {
public:
    TWriteVecAccessor(VecDeriv * v) : m_vector(v) {}

    virtual ~TWriteVecAccessor() {}

    unsigned size() const override { return m_vector->size(); }

    const std::type_info * getValTypeInfo() const override { return &typeid(typename VecDeriv::value_type); }

    const std::type_info * getVecTypeInfo() const override { return &typeid(VecDeriv); }

    Real * data() const override { return (Real*) m_vector->data();}

    unsigned value_size() const override { return sizeof(typename VecDeriv::value_type) / sizeof(Real); }

    unsigned raw_size() const override { return m_vector->size() * sizeof(typename VecDeriv::value_type); }

    Real * get(unsigned i) const override { return (Real*) &(*m_vector)[i]; }

    void update() override {}

private:
    VecDeriv * m_vector;
};

}
