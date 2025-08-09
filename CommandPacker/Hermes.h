#pragma once
#include <stdint.h>
#include <stdlib.h>
#ifdef __GNUC__
#define ENDIAN __BYTE_ORDER__ // 1234 when little, 4321 when big
#define FLT_SIZE __SIZEOF_FLOAT__
#define DBL_SIZE __SIZEOF_DOUBLE__
#if __GCC_IEC_559 == 0
//#error "IEC559 support not found"
#endif

#else
// define it yourself
#define ENDIAN 1234
#define FLT_SIZE 4
#define DBL_SIZE 8
#ifndef __STDC_IEC_559__
//#error "IEC559 support not found"
#endif
#endif

#define FLT16SUPPORT 0
// switches off support for float 16 if set to 0
#define EMBEDDED 1
// switches off asserts if set 1
/**
 * use compile time defines to create a bunch of unions that contain the sign and exponent and mantissa of the different struct types
 *  Overlay this using the system type
 *
 */

template <typename T>
union dataConvert
{
    T myVar;
    uint8_t buffer[sizeof(T)];
};

// Flips the byte order
void flipEndian(uint8_t *buffer, uint8_t *dest, size_t destSize, size_t inputSize);

// Direct Copy
void copyData(uint8_t *source, uint8_t *dest, size_t size);

class GenericFloat
{
private:
    uint64_t sign_bit;
    uint64_t exponent;
    uint64_t fraction;

    uint64_t translated_exponent;
    uint64_t translated_fraction;

    uint8_t CapturedFloatSize;

    template <typename T>
    void deconstructFloat64(T var);
    template <typename T>
    void deconstructFloat32(T var);
    template <typename T>
    void deconstructFloat16(T var);

    void translateToF64(); // converts the sign bit and exponent and fraction to fit within these fields
    void translateToF32();
#if FLT16SUPPORT
    void translateToF16();
#endif
#if ENDIAN == 1234
    struct float32
    {
        uint32_t fraction : 23;
        uint32_t exponent : 8;
        uint32_t sign_bit : 1;
    };
    struct float64
    {
        uint64_t fraction : 52;
        uint64_t exponent : 11;
        uint64_t sign_bit : 1;
    };
#if FLT16SUPPORT
    struct float16
    {
        uint16_t fraction : 10;
        uint16_t exponent : 5;
        uint16_t sign_bit : 1;
    };
#endif
#else
    struct float32
    {
        uint32_t sign_bit : 1;
        uint32_t exponent : 8;
        uint32_t fraction : 23;
    };
    struct float64
    {
        uint64_t sign_bit : 1;
        uint64_t exponent : 11;
        uint64_t fraction : 52;
    };
#if FLT16SUPPORT
    struct float16
    {
        uint16_t sign_bit : 1;
        uint16_t exponent : 5;
        uint16_t fraction : 10;
    };
#endif
#endif
    template <typename T>
    union sysfloatT
    {
        T sf;
        float f;
    };
    template <typename T>
    union sysdoubleT
    {
        T sf;
        double f;
    };
    template <typename T, typename U>
    union ByteReader // used to overlay the struct onto the float to extract the bits
    {
        T var;
        U bytes;
    };

public:
    GenericFloat(float Var);
    GenericFloat(double Var);
    GenericFloat(uint32_t var);
#if FLT16SUPPORT
    GenericFloat(uint16_t var);
#endif
    GenericFloat(uint64_t var);

    double constructSystemDouble();
    float constructSystemFloat(); // may have the same effect if the lengths are the same

    template <typename T>
    T getInteger(); // return a numeric representation of the float to a given type T
    // if its bigger, then you will get a stretched float,
    // if its smaller it will be compressed.
    //  Regardless the value when read as a float or a double (depending on the given size and all that) will be valid on the CURRENT system

    uint8_t getDataSize() const
    {
        return CapturedFloatSize;
    }; // returns bit size (CapturedFloatSize). Helps if u want to get a lossless direct version in a system that can
};

class Translator
{
public:
    Translator();
    // Supports most integer types
    template <typename OutputType, typename InputType>
    OutputType modifyInt(InputType input);

    // These are lossy precision
    uint64_t packDouble(double input);
    double unpackDouble(uint64_t input);

    uint32_t packFloat(float input);
    float unpackFloat(uint32_t input);
};

// Due to some weird bullshit with the C++ compiler, we have to have template functions in the header.
// FML
//  Supports most integer types
template <typename OutputType, typename InputType>
OutputType Translator::modifyInt(InputType input)
{
    union dataConvert<InputType> inputConverter;
    inputConverter.myVar = input;

    // Create an output
    union dataConvert<OutputType> outputConverter;
    outputConverter.myVar = 0; // clear before writing

// Network order requires big endian
// If the system isn't big endian, we need to switch the byte order
#if ENDIAN == 1234
    flipEndian(inputConverter.buffer, outputConverter.buffer, sizeof(OutputType), sizeof(InputType));
// Otherwise we directly copy
#else
    copyData(inputConverter.buffer, outputConverter.buffer, sizeof(InputType));
#endif
    return outputConverter.myVar;
}