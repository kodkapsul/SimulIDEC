/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>
#include <utility>
#include <vector>

#include "mcutypes.h"
#include "stdstring.h"

class DataSpace;

uint8_t getBitMask( std::vector<std::string> bitList, DataSpace* mcu ); // Get mask for a group of bits in a Register
template<typename List>
uint8_t getBitMask( const List& bitList, DataSpace* mcu )
{
    std::vector<std::string> converted;
    for( const auto& bit : bitList ) converted.push_back( simulator::toStdString( bit ) );
    return getBitMask( std::move( converted ), mcu );
}

regBits_t getRegBits( std::string bitNames, DataSpace* mcu ); // Get a set of consecutive bits in a Register
template<typename String>
regBits_t getRegBits( const String& bitNames, DataSpace* mcu )
{ return getRegBits( simulator::toStdString( bitNames ), mcu ); }

static inline uint8_t overrideBits( uint8_t val, regBits_t bits ) // Replace bits in val with current value in register bits.reg
{
    return (val & ~bits.mask) | (*(bits.reg) | bits.mask);
}

static inline void replaceBits( uint8_t val, regBits_t bits ) // Replace bits in register with value
{
    *bits.reg &= ~bits.mask;
    *bits.reg |= val & bits.mask;
}

static inline uint8_t getRegBits( uint8_t val, regBits_t rb )
{
    return (val & rb.mask);
}

static inline uint8_t getRegBitsVal( regBits_t rb )
{
    return (*rb.reg & rb.mask)>>rb.bit0;
}

static inline uint8_t getRegBitsVal( uint8_t val, regBits_t rb )
{
    return (val & rb.mask)>>rb.bit0;
}

static inline uint8_t getRegBitsBool( regBits_t rb )
{
    return (*rb.reg & rb.mask) > 0;
}

static inline uint8_t getRegBitsBool( uint8_t val, regBits_t rb )
{
    return (val & rb.mask) > 0;
}

static inline void setRegBits( regBits_t bits )
{
    *(bits.reg) |= bits.mask;
}

static inline void clearRegBits( regBits_t bits ) // Clear bits in a Register
{
    *(bits.reg) &= ~bits.mask;
}

static inline void writeRegBits( regBits_t bits, bool value ) // Set/Clear bits in a Register
{
    if( value ) setRegBits( bits );
    else        clearRegBits( bits );
}

void writeBitsToReg( regBits_t bits, bool value, DataSpace* mcu ); // Write bits in a Register calling watchers

