#include "Hermes.h"
#include <stdint.h>
#include <stdlib.h>
// Flips the byte order
void flipEndian(uint8_t *buffer, uint8_t *dest, size_t destSize, size_t inputSize)
{
    // Copy in reverse order to temp
    for (size_t index = 0; index < destSize; index++)
    {
        if (index < inputSize)
        {
            dest[destSize - index - 1] = buffer[index];
        }
        else
        {
            dest[destSize - index - 1] = 0; // zero pad if the input is small
        }
    }
}

void copyData(uint8_t *source, uint8_t *dest, size_t size)
{
    for (size_t index = 0; index < size; index++)
    {
        dest[index] = source[index];
    }
}

Translator::Translator()
{
}

// These are lossy precision
uint64_t Translator::packDouble(double input)
{
    GenericFloat ProvidedInput(input);
    auto IntegerValue = ProvidedInput.getInteger<uint64_t>();
    return modifyInt<uint64_t>(IntegerValue); // hton
}

double Translator::unpackDouble(uint64_t input)
{
    input = modifyInt<uint64_t>(input); // ntoh
    GenericFloat ProvidedInput(input);
    return ProvidedInput.constructSystemDouble();
}

uint32_t Translator::packFloat(float input)
{
    GenericFloat ProvidedInput(input);
    auto IntegerValue = ProvidedInput.getInteger<uint32_t>();
    return modifyInt<uint32_t>(IntegerValue); // hton
}

float Translator::unpackFloat(uint32_t input)
{
    input = modifyInt<uint32_t>(input); // ntoh
    GenericFloat ProvidedInput(input);
    return ProvidedInput.constructSystemFloat();
}

GenericFloat::GenericFloat(float Var)
{

#if FLT_SIZE == 4
    deconstructFloat32(Var);
#elif (FLT_SIZE == 2) && FLT16SUPPORT
    deconstructFloat16(Var);
#else
#error "Float size is not supported"
#endif
}

GenericFloat::GenericFloat(double Var)
{
#if DBL_SIZE == 8

    deconstructFloat64(Var);

#elif DBL_SIZE == 4

    deconstructFloat32(Var);

#elif (DBL_SIZE == 2) && FLT16SUPPORT

    deconstructFloat16(Var);

#else
#error "Double size is not supported"
#endif
}

template <typename T>
void GenericFloat::deconstructFloat32(T var)
{
#if EMBEDDED == 0
    if (sizeof(T) != 4)
        throw std::runtime_error("Cannot construct float 32 from non 32 bit object");
#endif
    union ByteReader<T, float32> Reader;
    Reader.var = var;
    sign_bit = Reader.bytes.sign_bit;
    exponent = Reader.bytes.exponent;
    fraction = Reader.bytes.fraction;
    CapturedFloatSize = 4;
}
#if FLT16SUPPORT
GenericFloat::GenericFloat(uint16_t var)
{

    deconstructFloat16(var);
}
#endif

GenericFloat::GenericFloat(uint32_t var)
{

    deconstructFloat32(var);
}

GenericFloat::GenericFloat(uint64_t var)
{

    deconstructFloat64(var);
}

#if FLT16SUPPORT
template <typename T>
void GenericFloat::deconstructFloat16(T var)
{

    union ByteReader<T, float16> Reader;
    Reader.var = var;
    sign_bit = Reader.bytes.sign_bit;
    exponent = Reader.bytes.exponent;
    fraction = Reader.bytes.fraction;
    CapturedFloatSize = 2;
}
#endif
template <typename T>
void GenericFloat::deconstructFloat64(T var)
{
    union ByteReader<T, float64> Reader;
    Reader.var = var;
    sign_bit = Reader.bytes.sign_bit;
    exponent = Reader.bytes.exponent;
    fraction = Reader.bytes.fraction;
    CapturedFloatSize = 8;
}

void GenericFloat::translateToF64()
{
    if (CapturedFloatSize == 8)
    {
        translated_exponent = exponent;
        translated_fraction = fraction;
    }
    else if (CapturedFloatSize == 4)
    {
        // 32 bit to 64 bit conversion
        translated_exponent = exponent - 127 + 1023; // change the bias
        translated_fraction = fraction;
    }
#if FLT16SUPPORT
    else if (CapturedFloatSize == 2)
    {
        // 16 bit to 64 bit conversion
        translated_exponent = exponent - 15 + 1023; // change the bias
        translated_fraction = fraction;
    }
#endif
}

void GenericFloat::translateToF32()
{
    if (CapturedFloatSize == 8)
    {
        // 64 bit to 32 bit lossy conversion
        translated_exponent = exponent - 1023 + 127;
        translated_fraction = fraction;
        if (translated_exponent >= 255)
        {
            translated_exponent = 255;
            translated_fraction = 0;
        }
        else if (translated_exponent <= 0)
        {
            translated_exponent = 0;
            translated_fraction = 0;
        }
        else
        {
            translated_fraction = fraction >> (52 - 23); // 52 fraction bits in 64 bit floats, 23 fraction bits in 32 bit floats
        }
    }
    else if (CapturedFloatSize == 4)
    {
        translated_exponent = exponent;
        translated_fraction = fraction;
    }
#if FLT16SUPPORT
    else if (CapturedFloatSize == 2)
    {
        // 16 bit to 32 bit conversion
        translated_exponent = exponent - 15 + 127; // change the bias
        translated_fraction = fraction;
    }
#endif
}
#if FLT16SUPPORT
void GenericFloat::translateToF16()
{
    if (CapturedFloatSize == 8)
    {
        // 64 bit to 16 bit lossy conversion
        translated_exponent = exponent - 1023 + 15;
        translated_fraction = fraction;
        if (translated_exponent >= 31) // 2^5-1, where 5 is the bits for the exponent
        {
            translated_exponent = 31;
            translated_fraction = 0;
        }
        else if (translated_exponent <= 0)
        {
            translated_exponent = 0;
            translated_fraction = 0;
        }
        else
        {
            translated_fraction = fraction >> (52 - 10); // 52 fraction bits in 64 bit floats, 10 fraction bits in 16 bit floats
        }
    }
    else if (CapturedFloatSize == 4)
    {
        // 32 bit to 16 bit lossy conversion

        translated_exponent = exponent - 127 + 15; // change the bias

        translated_fraction = fraction;
        if (translated_exponent >= 31) // 2^5-1, where 5 is the bits for the exponent
        {
            translated_exponent = 31;
            translated_fraction = 0;
        }
        else if (translated_exponent <= 0)
        {
            translated_exponent = 0;
            translated_fraction = 0;
        }
        else
        {
            translated_fraction = fraction >> (23 - 10); // 23 fraction bits in 32 bit floats, 10 fraction bits in 16 bit floats
        }
    }
    else if (CapturedFloatSize == 2)
    {
        translated_exponent = exponent;
        translated_fraction = fraction;
    }
}
#endif
double GenericFloat::constructSystemDouble()
{
#if DBL_SIZE == 8
    translateToF64();
    union sysdoubleT<uint64_t> translator;
    translator.sf = 0;
    translator.sf = (sign_bit << 63) | (translated_exponent << 52) | translated_fraction;
    return translator.f;

#elif DBL_SIZE == 4

    translateToF32();
    union sysdoubleT<uint32_t> translator;
    translator.sf = 0;
    translator.sf = (sign_bit << 31) | (translated_exponent << 23) | translated_fraction;
    return translator.f;

#elif DBL_SIZE == 2 && FLT16SUPPORT

    translateToF16();
    union sysdoubleT<uint16_t> translator;
    translator.sf = 0;
    translator.sf = (sign_bit << 15) | (translated_exponent << 10) | translated_fraction;
    return translator.f;

#else
#error "Unsupported double size"
#endif
}

float GenericFloat::constructSystemFloat()
{
#if FLT_SIZE == 4
    translateToF32();
    union sysfloatT<uint32_t> translator;
    translator.sf = 0;
    translator.sf = (sign_bit << 31) | (translated_exponent << 23) | translated_fraction;
    return translator.f;

#elif FLT_SIZE == 2 && FLT16SUPPORT

    translateToF16();
    union sysfloatT<uint16_t> translator;
    translator.sf = 0;
    translator.sf = (sign_bit << 15) | (translated_exponent << 10) | translated_fraction;
    return translator.f;

#else
#error "Unsupported float size"
#endif
}
template <typename T>
T GenericFloat::getInteger()
{
    if (sizeof(T) == 8)
    {
        translateToF64();

        return (sign_bit << 63) | (translated_exponent << 52) | translated_fraction;
    }
    else if (sizeof(T) == 4)
    {
        translateToF32();

        return (sign_bit << 31) | (translated_exponent << 23) | translated_fraction;
    }
#if FLT16SUPPORT
    else if (sizeof(T) == 2)
    {
        translateToF16();

        return (sign_bit << 15) | (translated_exponent << 10) | translated_fraction;
    }
#endif
    else
    {
#if EMBEDDED == 1
        return 0;
#elif FLT16SUPPORT
        static_assert(sizeof(T) == 8 || sizeof(T) == 4 || sizeof(T) == 2, "Unsupported integer size");
#else
        static_assert(sizeof(T) == 8 || sizeof(T) == 4, "Unsupported integer size");
#endif
    }
}
