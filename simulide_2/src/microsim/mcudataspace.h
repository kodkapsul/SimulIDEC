/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QMap>
#include <string>
#include <utility>
#include <vector>

#include "mcutypes.h"
#include "ramtable.h"
#include "stdstring.h"

class RamTable;

class DataSpace
{
    public:
        DataSpace();
        ~DataSpace();

        void initialize();

        uint32_t ramSize()  { return m_ramSize; }
        uint8_t  getRamValue( int address );
        void     setRamValue( int address, uint8_t value );
        uint8_t* getRam() { return m_dataMem.data(); }  // Get pointer to Ram data
        uint16_t getMapperAddr( uint16_t addr ) { return m_addrMap[addr]; } // Get mapped addresses in Data space

        uint16_t getRegAddress( std::string reg );  // Get Reg address by name
        uint8_t* getReg( std::string reg );         // Get pointer to Reg data by name
        bool     regExist( std::string reg ) { return m_regInfo.contains( reg ); }

        template<typename String>
        uint16_t getRegAddress( const String& reg )
        { return getRegAddress( simulator::toStdString( reg ) ); }
        template<typename String>
        uint8_t* getReg( const String& reg )
        { return getReg( simulator::toStdString( reg ) ); }
        template<typename String>
        bool regExist( const String& reg )
        { return regExist( simulator::toStdString( reg ) ); }
        uint8_t  readReg( uint16_t addr );         // Read Register (call watchers)
        void     writeReg(uint16_t addr, uint8_t v, bool masked=true);// Write Register (call watchers)

        RamTable* getRamTable() { return m_ramTable; }

        QMap<std::string, uint8_t>*       bitMasks() { return &m_bitMasks; }
        QMap<std::string, uint16_t>*      bitRegs() { return &m_bitRegs; }
        QMap<std::string, regInfo_t>*     regInfo()  { return &m_regInfo; }
        QHash<uint16_t, McuSignal*>* readSignals() { return &m_readSignals; }
        QHash<uint16_t, McuSignal*>* writeSignals() { return &m_writeSignals; }

        void setStatusBits( std::vector<std::string> bits ) { m_statusBits = std::move( bits ); }
        template<typename List>
        void setStatusBits( const List& bits )
        {
            std::vector<std::string> converted;
            for( const auto& bit : bits ) converted.push_back( simulator::toStdString( bit ) );
            setStatusBits( std::move( converted ) );
        }
        std::vector<std::string> getStatusBits() { return m_statusBits; }

        bool isCpuRead() { return m_isCpuRead; }

        int m_regOverride;                         // Register value is overriden at write time

    protected:
        uint16_t m_regStart;                       // First address of SFR section
        uint16_t m_regEnd;                         // Last  address of SFR Section

        bool m_isCpuRead;
        uint32_t m_ramSize;
        std::vector<uint8_t>  m_dataMem;           // Whole Ram space including Registers
        std::vector<uint16_t> m_addrMap;           // Maps addresses in Data space
        std::vector<uint8_t>  m_regMask;           // Registers Write mask

        QMap<std::string, regInfo_t> m_regInfo;    // Access Reg Info by register name
        QHash<uint16_t, McuSignal*> m_readSignals; // Access read Reg Signals by Reg address
        QHash<uint16_t, McuSignal*> m_writeSignals;// Access write Reg Signals by Reg address
        QMap<std::string, uint8_t>  m_bitMasks;    // Access Bit mask by bit name
        QMap<std::string, uint16_t> m_bitRegs;     // Access Reg. address by bit name

        uint16_t m_sregAddr;                       // STATUS Reg Address
        std::vector<std::string> m_statusBits;

        RamTable* m_ramTable;
};
