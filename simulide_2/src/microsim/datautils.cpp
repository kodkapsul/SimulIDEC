/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <algorithm>

#include "datautils.h"
#include "mcudataspace.h"

uint8_t getBitMask( std::vector<std::string> bitList, DataSpace* mcu ) // Get mask for a group of bits in a Register
{
    uint8_t bitMask = 0;
    for( std::string bitName : bitList )
    {
        bitName.erase( std::remove( bitName.begin(), bitName.end(), ' ' ), bitName.end() );
        auto it = mcu->bitMasks()->find( bitName );
        if( it != mcu->bitMasks()->end() ) bitMask |= it->second;
    }
    return bitMask;
}

regBits_t getRegBits( std::string bitNames, DataSpace* mcu ) // Get a set of bits in a Register
{
    regBits_t regBits;
    std::vector<std::string> bitList;
    std::size_t start = 0;
    while( start <= bitNames.size() )
    {
        const std::size_t end = bitNames.find( ',', start );
        bitList.push_back( bitNames.substr( start, end == std::string::npos
                                                    ? std::string::npos : end-start ) );
        if( end == std::string::npos ) break;
        start = end + 1;
    }

    uint8_t mask = getBitMask( bitList, mcu );
    regBits.mask = mask;

    for( regBits.bit0=0; regBits.bit0<8; ++regBits.bit0 ) // Rotate mask to get initial bit
    {
        if( mask & 1 ) break;
        mask >>= 1;
    }
    auto regIt = mcu->bitRegs()->find( bitList.front() );
    regBits.regAddr = regIt == mcu->bitRegs()->end() ? 0 : regIt->second;
    uint8_t* ram = mcu->getRam();
    regBits.reg = ram + regBits.regAddr;

    return regBits;
}

void writeBitsToReg( regBits_t bits, bool value, DataSpace* mcu ) // Set/Clear bits in a Register
{
    if( value ) mcu->writeReg( bits.regAddr, *bits.reg |  bits.mask);
    else        mcu->writeReg( bits.regAddr, *bits.reg & ~bits.mask);
}
