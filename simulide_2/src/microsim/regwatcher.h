/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QDebug>
#include <string>
#include <utility>
#include <vector>

#include "mcudataspace.h"

template <class T>                // Add callback for Register changes by address
void watchRegister( uint16_t addr, int write
                  , T* inst, void (T::*func)(uint8_t)
                  , DataSpace* mcu, uint8_t mask=0xFF )
{
    //if( addr == 0 ) qDebug() << "Warning: watchRegister address 0 ";

    if( write )
    {
        auto& signalMap = *mcu->writeSignals();
        auto signalIt = signalMap.find( addr );
        if( signalIt == signalMap.end() )
        {
            signalIt = signalMap.emplace( addr, new McuSignal ).first;
        }
        signalIt->second->connect( inst, func, mask );
    }else{
        auto& signalMap = *mcu->readSignals();
        auto signalIt = signalMap.find( addr );
        if( signalIt == signalMap.end() )
        {
            signalIt = signalMap.emplace( addr, new McuSignal ).first;
        }
        signalIt->second->connect( inst, func, mask  );
    }
}

template <class T>                // Add callback for Register changes by names
void watchRegNames( std::string regNames, int write
                  , T* inst, void (T::*func)(uint8_t)
                  , DataSpace* mcu)
{
    if( regNames.empty() ) return;

    std::size_t start = 0;
    while( start <= regNames.size() )
    {
        const std::size_t separator = regNames.find( ',', start );
        const std::string reg = regNames.substr( start, separator == std::string::npos
                                                        ? std::string::npos : separator-start );
        auto regIt = mcu->regInfo()->find( reg );
        if( regIt == mcu->regInfo()->end() )
        {
            qDebug() << "ERROR: Register not found: " << QString::fromStdString( reg );
        }else{
            uint16_t addr = regIt->second.address;
            watchRegister( addr, write, inst, func, mcu );
        }
        if( separator == std::string::npos ) break;
        start = separator + 1;
    }
}

template <class String, class T>
void watchRegNames( const String& regNames, int write, T* inst
                  , void (T::*func)(uint8_t), DataSpace* mcu )
{
    watchRegNames( simulator::toStdString( regNames ), write, inst, func, mcu );
}

template <class T>              // Add callback for Register bit changes by names
void watchBitNames( std::string bitNames, int write
              , T* inst, void (T::*func)(uint8_t)
              , DataSpace* mcu )
{
    if( bitNames.empty() ) return;

    std::vector<std::string> bitList;
    std::size_t start = 0;
    while( start <= bitNames.size() )
    {
        const std::size_t separator = bitNames.find( ',', start );
        bitList.push_back( bitNames.substr( start, separator == std::string::npos
                                                   ? std::string::npos : separator-start ) );
        if( separator == std::string::npos ) break;
        start = separator + 1;
    }
    const uint8_t bitMask = getBitMask( bitList, mcu );

    auto regIt = mcu->bitRegs()->find( bitList.front() );
    const uint16_t regAddr = regIt == mcu->bitRegs()->end() ? 0 : regIt->second;

    if( regAddr )
        watchRegister( regAddr, write, inst, func, mcu, bitMask );
}

template <class String, class T>
void watchBitNames( const String& bitNames, int write, T* inst
                  , void (T::*func)(uint8_t), DataSpace* mcu )
{
    watchBitNames( simulator::toStdString( bitNames ), write, inst, func, mcu );
}
