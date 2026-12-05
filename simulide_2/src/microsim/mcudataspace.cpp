/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QDebug>
#include <algorithm>
#include <cctype>

#include "mcudataspace.h"
#include "datautils.h"
#include "utils.h"

DataSpace::DataSpace()
{
    m_sregAddr = 0;
    m_ramSize  = 0;
    m_regStart = 0xFFFF;
    m_regEnd   = 0;
}

DataSpace::~DataSpace()
{
    for( const auto& entry : m_readSignals )
        delete entry.second;

    for( const auto& entry : m_writeSignals )
        delete entry.second;

    m_readSignals.clear();
    m_writeSignals.clear();
    m_dataMem.clear();
}

void DataSpace::initialize()
{
    m_isCpuRead = true;   // RAM read is cpu read by default

    for( uint i=0; i<m_dataMem.size(); i++ ) writeReg( i, 0, false );

    for( const auto& entry : m_regInfo )  // Set Registers Reset Values
    {
        const regInfo_t& regInfo = entry.second;
        if( regInfo.resetVal != 0 )
        {
            writeReg( regInfo.address, regInfo.resetVal, false );
            m_dataMem[regInfo.address] = regInfo.resetVal;
        }
    }
}

uint8_t DataSpace::readReg( uint16_t addr )
{
    uint8_t v = m_dataMem[addr];
    auto signalIt = m_readSignals.find( addr );
    if( signalIt != m_readSignals.end() )
    {
        McuSignal* regSignal = signalIt->second;
        m_regOverride = -1;
        regSignal->emitValue( v );
        if( m_regOverride >= 0 ) v = (uint8_t)m_regOverride; // Value overriden in callback
        else                     v = m_dataMem[addr];        // Timers update their counters in callback
    }
    return v;
}

void DataSpace::writeReg( uint16_t addr, uint8_t v, bool masked )
{
    uint8_t mask = 255;
    if( masked ) // Protect Read Only bits from being written
    {
        if( addr < m_regMask.size() ) mask = m_regMask[addr];
        if( mask != 0xFF && mask != 0x00 ) v = (m_dataMem[addr] & ~mask) | (v & mask);
    }
    auto signalIt = m_writeSignals.find( addr );
    if( signalIt != m_writeSignals.end() )
    {
        McuSignal* regSignal = signalIt->second;
        m_regOverride = -1;
        regSignal->emitValue( v );
        if( m_regOverride >= 0 ) v = (uint8_t)m_regOverride; // Value overriden in callback
    }
    if( mask != 0x00 ) m_dataMem[addr] = v;
}

uint16_t DataSpace::getRegAddress( std::string reg )// Get Reg address by name
{
    auto it = m_regInfo.find( reg );
    if( it != m_regInfo.end() ) return it->second.address;

    std::transform( reg.begin(), reg.end(), reg.begin(),
                    []( unsigned char c ){ return std::toupper( c ); } );
    it = m_regInfo.find( reg );
    return it == m_regInfo.end() ? 65535 : it->second.address;
}

uint8_t* DataSpace::getReg( std::string reg )  // Get pointer to Reg data by name
{
    auto it = m_regInfo.find( reg );
    if( it == m_regInfo.end() )
    {
        qDebug() << "Warning: Register not found:" << QString::fromStdString( reg ) <<"\n";
        return nullptr;
    }
    return &m_dataMem[it->second.address];
}

uint8_t DataSpace::getRamValue( int address ) // Read RAM from Mcu Monitor
{
    m_isCpuRead = false;
    uint8_t value = readReg( getMapperAddr(address) );
    m_isCpuRead = true;
    return value;
}

void DataSpace::setRamValue( int address, uint8_t value ) // Setting RAM from external source (McuMonitor)
{ writeReg( getMapperAddr(address), value ); }

