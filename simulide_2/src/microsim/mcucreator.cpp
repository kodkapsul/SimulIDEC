/***************************************************************************
 *   Copyright (C) 2020 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QDomDocument>
#include <QDebug>
#include <math.h>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <sstream>
#include <vector>

#include "mcucreator.h"
#include "circuitwidget.h"
#include "circuit.h"
#include "subcircuit.h"
#include "datautils.h"
#include "regwatcher.h"
#include "e_mcu.h"
#include "mcu.h"
#include "mcuport.h"
#include "ioport.h"
#include "mcupin.h"
#include "usarttx.h"
#include "usartrx.h"
#include "watcher.h"
#include "console.h"

// Cores
#include "avrcore.h"
#include "avrport.h"
#include "avrtimer.h"
#include "avrocunit.h"
#include "avrocm.h"
#include "avricunit.h"
#include "avrinterrupt.h"
#include "avrusart.h"
#include "avradc.h"
#include "avrtwi.h"
#include "avrspi.h"
#include "avrusi.h"
#include "avrwdt.h"
#include "avreeprom.h"
#include "avrcomparator.h"
#include "avrsleep.h"
#include "avrintosc.h"

#include "pic12core.h"
#include "pic14core.h"
#include "pic14ecore.h"
#include "picport.h"
#include "pictimer.h"
#include "picccpunit.h"
#include "picicunit.h"
#include "picinterrupt.h"
#include "pic14einterrupt.h"
#include "picusart.h"
#include "picmssp.h"
#include "pictwi.h"
#include "picspi.h"
#include "picadc.h"
#include "picdac.h"
#include "piccomparator.h"
#include "picvref.h"
#include "picwdt.h"
#include "piceeprom.h"
#include "picconfigword.h"
#include "picintosc.h"
#include "picsleep.h"

#include "i51core.h"
#include "i51timer.h"
#include "i51usart.h"
#include "i51port.h"

#include "mcs65core.h"

#include "z80core.h"
#include "ula_zx48k.h"

#include "scriptcpu.h"
#include "scriptport.h"
#include "scriptusart.h"
#include "scriptspi.h"
#include "scripttwi.h"
#include "scripttcp.h"
#include "scriptprop.h"
#include "scriptdisplay.h"

#include "utils.h"

namespace
{
bool parseUnsigned( const std::string& value, uint& result, int base=0 )
{
    result = 0;
    char* end = nullptr;
    errno = 0;
    unsigned long parsed = std::strtoul( value.c_str(), &end, base );
    while( end != value.c_str() && std::isspace( static_cast<unsigned char>( *end ) ) ) ++end;
    if( end == value.c_str() || *end != '\0' || errno == ERANGE
        || parsed > std::numeric_limits<uint>::max() ) return false;
    result = static_cast<uint>( parsed );
    return true;
}

uint parseUnsignedOrZero( const std::string& value, int base=0 )
{
    uint result = 0;
    parseUnsigned( value, result, base );
    return result;
}

bool parseSigned( const std::string& value, int& result )
{
    result = 0;
    char* end = nullptr;
    errno = 0;
    long parsed = std::strtol( value.c_str(), &end, 10 );
    while( end != value.c_str() && std::isspace( static_cast<unsigned char>( *end ) ) ) ++end;
    if( end == value.c_str() || *end != '\0' || errno == ERANGE
        || parsed < std::numeric_limits<int>::min() || parsed > std::numeric_limits<int>::max() ) return false;
    result = static_cast<int>( parsed );
    return true;
}

int parseSignedOrZero( const std::string& value )
{
    int result = 0;
    parseSigned( value, result );
    return result;
}

std::vector<std::string> splitNames( const std::string& names, bool removeSpaces=false )
{
    std::string value = names;
    if( removeSpaces )
        value.erase( std::remove( value.begin(), value.end(), ' ' ), value.end() );

    std::vector<std::string> result;
    std::size_t start = 0;
    while( start <= value.size() )
    {
        const std::size_t separator = value.find( ',', start );
        result.push_back( value.substr( start, separator == std::string::npos
                                                ? std::string::npos : separator-start ) );
        if( separator == std::string::npos ) break;
        start = separator + 1;
    }
    return result;
}

std::string valueOrEmpty( const std::vector<std::string>& values, std::size_t index )
{
    return index < values.size() ? values[index] : std::string();
}

double parseDoubleOrZero( const std::string& value )
{
    char* end = nullptr;
    errno = 0;
    double parsed = std::strtod( value.c_str(), &end );
    while( end != value.c_str() && std::isspace( static_cast<unsigned char>( *end ) ) ) ++end;
    if( end == value.c_str() || *end != '\0' || errno == ERANGE ) return 0.0;
    return parsed;
}
}

std::vector<DisplayArea*> McuCreator::m_displays;
bool McuCreator::m_console;

std::string McuCreator::m_core;
std::string McuCreator::m_CompName;
std::filesystem::path McuCreator::m_basePath;
std::string McuCreator::m_txRegName;
Mcu*    McuCreator::m_mcuComp = nullptr;
eMcu*   McuCreator::mcu = nullptr;
McuTwi* McuCreator::m_twi = nullptr;
McuSpi* McuCreator::m_spi = nullptr;
bool    McuCreator::m_newStack;
QDomElement McuCreator::m_stackEl;
std::vector<ScriptPerif*> McuCreator::m_scriptPerif;


int McuCreator::createMcu( Mcu* mcuComp, std::string name )
{
    m_CompName = name;
    m_mcuComp  = mcuComp;
    m_newStack = false;
    m_console  = false;
    m_scriptPerif.clear();
    m_displays.clear();

    m_twi = nullptr;
    m_spi = nullptr;

    mcu = &(mcuComp->m_eMcu);
#ifdef Q_OS_WIN
    std::filesystem::path dataFile = mcuComp->m_dataFile.toStdWString();
#else
    std::filesystem::path dataFile = std::filesystem::u8path( mcuComp->m_dataFile.toStdString() );
#endif
    std::error_code pathError;
    dataFile = std::filesystem::absolute( dataFile, pathError );
    if( pathError )
    {
        qDebug() << "McuCreator::createMcu: Could not resolve path for:"
                 << mcuComp->m_dataFile;
        return 1;
    }

    m_basePath = dataFile.parent_path();
    int error = processFile( dataFile.filename().u8string() );

    if( error == 0 ) m_mcuComp->setupMcu();

    return error;
}

int McuCreator::processFile( std::string fileName )
{
    fileName = (m_basePath / std::filesystem::u8path( fileName )).u8string();
    QDomDocument domDoc = fileToDomDoc( fileName, "McuCreator::processFile" );
    if( domDoc.isNull() ) return 1;

    QDomElement root = domDoc.documentElement();

    std::string tagName = root.tagName().toStdString();

    if( tagName != "mcu" && tagName != "iou" && tagName != "mpu" && tagName != "parts")
    {
        QDomNode node = root.firstChild();

        while( !node.isNull() )
        {
            root = node.toElement();
            tagName = root.tagName().toStdString();
            if( tagName == "mcu" || tagName == "mpu" || tagName == "iou" || tagName == "parts" ) break;
            node = node.nextSibling();
        }
    }

    if( root.hasAttribute("core") )
    {
        m_core = root.attribute("core").toStdString();

        if( root.hasAttribute("data") )       createDataMem( parseUnsignedOrZero( root.attribute("data").toStdString() ) );
        if( root.hasAttribute("prog") )       createProgMem( parseUnsignedOrZero( root.attribute("prog").toStdString() ) );
        if( root.hasAttribute("progword") )   mcu->m_wordSize = parseUnsignedOrZero( root.attribute("progword").toStdString() );
        if( root.hasAttribute("progpage") )   mcu->m_pgmPage = parseUnsignedOrZero( root.attribute("progpage").toStdString() );
        if( root.hasAttribute("eeprom") )     createRomMem( parseUnsignedOrZero( root.attribute("eeprom").toStdString() ) );
        if( root.hasAttribute("inst_cycle") ) mcu->setInstCycle( parseDoubleOrZero( root.attribute("inst_cycle").toStdString() ) );
        if( root.hasAttribute("cpu_cycle") )  mcu->m_cPerTick = parseDoubleOrZero( root.attribute("cpu_cycle").toStdString() );
        if( root.hasAttribute("freq") )       m_mcuComp->m_uiFreq = parseDoubleOrZero( root.attribute("freq").toStdString() );
    }

    int error = 0;
    QDomNode node = root.firstChild();
    while( !node.isNull() )
    {
        QDomElement el = node.toElement();
        std::string part = el.tagName().toStdString();

        if     ( part == "regblock" )   createRegisters( &el );
        else if( part == "datablock" )  createDataBlock( &el );
        else if( part == "progblock" )  createProgBlock( &el );
        else if( part == "stack" )      { m_stackEl = el; m_newStack = true; }
        else if( part == "interrupts" ) createInterrupts( &el );
        else if( part == "port" )       createMcuPort( &el );
        else if( part == "mcuport" )    createMcuPort( &el );
        else if( part == "ioport" )     createIoPort( &el );
        else if( part == "timer" )      createTimer( &el );
        else if( part == "ocm" )        createOcm( &el );
        else if( part == "ccpunit" )    createCcpUnit( &el );
        else if( part == "msspunit" )   createMsspUnit( &el );
        else if( part == "usart" )      createUsart( &el );
        else if( part == "twi" )        createTwi( &el );
        else if( part == "spi" )        createSpi( &el );
        else if( part == "tcp" )        createTcp( &el );
        else if( part == "usi" )        createUsi( &el );
        else if( part == "adc" )        createAdc( &el );
        else if( part == "dac" )        createDac( &el );
        else if( part == "comp" )       createAcomp( &el );
        else if( part == "vref" )       createVref( &el );
        else if( part == "wdt" )        createWdt( &el );
        else if( part == "rom" )        createEeprom( &el );
        else if( part == "sleep" )      createSleep( &el );
        else if( part == "configwords") createCfgWord( &el );
        else if( part == "intosc")      createIntOsc( &el );
        else if( part == "display" )    createDisplay( &el );
        else if( part == "console" )    m_console = true;

        else if( part == "include" )
        {
            error = processFile( el.attribute("file").toStdString() );
            if( error ) return error;
        }
        node = node.nextSibling();
    }
    if( root.hasAttribute("core") )
    {
        if     ( m_core == "AVR" )      mcu->m_cpu = new AvrCore( mcu );
        else if( m_core == "Pic12" )    mcu->m_cpu = new Pic12Core( mcu );
        else if( m_core == "Pic14" )    mcu->m_cpu = new Pic14Core( mcu );
        else if( m_core == "Pic14e" )   mcu->m_cpu = new Pic14eCore( mcu );
        else if( m_core == "8051" )     mcu->m_cpu = new I51Core( mcu );
        else if( m_core == "6502" )     mcu->m_cpu = new Mcs65Cpu( mcu );
        else if( m_core == "Z80" )      mcu->m_cpu = new Z80Core( mcu );
        else if( m_core == "Z80ULA" )   mcu->m_cpu = new ULA_ZX48k( mcu );
        else if( m_core == "scripted" )
        {
            ScriptCpu* cpu = new ScriptCpu( mcu );
            mcu->m_cpu = cpu;
            m_mcuComp->m_scripted = true;

            //if( root.attribute("linkable") == "true"
            // || root.attribute("linker"  ) == "true" )
                m_mcuComp->setScriptCpu( cpu );

            node = root.firstChild();
            while( !node.isNull() )
            {
                QDomElement e = node.toElement();
                const std::string part = e.tagName().toStdString();

                if( part == "propertygroup" )  // Properties in .mcu file
                {
                    SubCircuit* subC = Circuit::self()->getSubcircuit();
                    const std::string group = e.attribute("name").toStdString();

                    std::vector<ComProperty*> mcuProps;
                    std::vector<ComProperty*> subProps;

                    QDomNode node = e.firstChild();
                    while( !node.isNull() )
                    {
                        QDomElement el = node.toElement();

                        if( el.tagName() == "property" )
                        {
                            const std::string name = el.attribute("name").toStdString();
                            std::string label = el.attribute("label").toStdString();
                            const std::string type = el.attribute("type").toStdString();
                            const std::string unit = el.attribute("unit").toStdString();

                            if( label.empty() ) label = name;

                            ComProperty* p = cpu->addProperty( name, label, type, unit );

                            if( el.attribute("add") == "true" ) subProps.push_back( p );
                            else                                mcuProps.push_back( p );
                        }
                        node = node.nextSibling();
                    }
                    propGroup* pg = m_mcuComp->getPropGroup( group );
                    if( pg ){
                        for( ComProperty* p : mcuProps ) m_mcuComp->addProperty( group, p );
                    }
                    else m_mcuComp->addPropGroup( group, mcuProps );

                    if( subC ){
                        pg = subC->getPropGroup( group );
                        if( pg ){
                            for( ComProperty* p : subProps ) subC->addProperty( group, p/*, false*/ ); // If false properties are saved but not set at circuit open
                        }
                        else subC->addPropGroup( group, subProps );
                    }
                }
                node = node.nextSibling();
            }
            cpu->setPeriferals( m_scriptPerif );

            cpu->setScriptFile(
                (m_basePath / std::filesystem::u8path(
                    root.attribute("script").toStdString() )).u8string() );
        }
        else mcu->m_cpu = new Mcu8bits( mcu );

        if( !m_displays.empty() )
        {
            mcu->m_cpu->createWatcher();
            for( DisplayArea* display : m_displays )
            {
                mcu->m_cpu->m_display = display;
                mcu->m_cpu->getWatcher()->addWidget( display );
            }
        }
        if( m_console )
        {
            mcu->m_cpu->createWatcher();
            mcu->m_cpu->getWatcher()->addConsole();
        }
        if( m_newStack ) createStack( &m_stackEl );
    }

    if( root.hasAttribute("clkpin") )
    {
        mcu->m_clkPin = mcu->getIoPin( root.attribute("clkpin").toStdString() );
    }
    return 0;
}

void McuCreator::createCfgWord( QDomElement* e )
{
    const std::string name = e->attribute("name").toStdString();
    const std::string type = e->attribute("type").toStdString();

    ConfigWord* cfgWord = nullptr;
    if( m_core.rfind( "Pic14", 0 ) == 0 )
        cfgWord = PicConfigWord::createCfgWord( mcu, name, type );
    if( !cfgWord ) return;

    mcu->m_cfgWord = cfgWord;

    QDomNode node = e->firstChild();
    while( !node.isNull() )
    {
        QDomElement el = node.toElement();
        if( el.tagName() == "word" )
        {
            //QString name = el.attribute("name");
            uint16_t addr  = parseUnsignedOrZero( el.attribute("address").toStdString(), 16 );
            uint16_t value = parseUnsignedOrZero( el.attribute("value").toStdString(), 16 );
            cfgWord->m_cfgWords[addr] = value;
        }
        node = node.nextSibling();
    }
}

void McuCreator::createProgMem( uint32_t size )
{
    mcu->m_flashSize = size;
    if     ( m_core == "Pic12" )  mcu->m_progMem.resize( size, 0x0FFF );
    else if( m_core == "Pic14" )  mcu->m_progMem.resize( size, 0x3FFF );
    else if( m_core == "Pic14e" ) mcu->m_progMem.resize( size, 0x3FFF );
    else                          mcu->m_progMem.resize( size, 0xFFFF );
}

void McuCreator::createDataMem( uint32_t size )
{
    mcu->m_ramSize = size;
    mcu->m_dataMem.resize( size, 0 );
    mcu->m_addrMap.resize( size, 0xFFFF ); // Not Maped values = 0xFFFF -> don't exist
}

void McuCreator::createRomMem( uint32_t size )
{
    if( size == 0 ) return;

    mcu->m_romSize = size;
    mcu->m_eeprom.assign( size, 0xFF );
}

void McuCreator::createEeprom( QDomElement* e )
{
    McuEeprom* eeprom = nullptr;
    std::string eepromName = e->attribute("name").toStdString();

    if     ( m_core == "AVR" )    eeprom = new AvrEeprom( mcu, eepromName );
    else if( m_core == "Pic14" )  eeprom = new PicEeprom( mcu, eepromName );
    else if( m_core == "Pic14e" ) eeprom = new PicEeprom( mcu, eepromName );
    else return;

    mcu->m_modules.emplace_back( eeprom );

    setConfigRegs( e, eeprom );

    if( e->hasAttribute("dataregs") ){
        const std::string regs = e->attribute("dataregs").toStdString();
        eeprom->m_dataReg = mcu->getReg( regs.substr( 0, regs.find(',') ) );
    }

    if( e->hasAttribute("addressreg") )
    {
        const std::string regs = e->attribute("addressreg").toStdString();
        const std::size_t separator = regs.find(',');
        const std::string lowByte = regs.substr( 0, separator );
        const std::size_t nextSeparator = separator == std::string::npos
                                        ? std::string::npos : regs.find( ',', separator+1 );
        const std::string highByte = separator == std::string::npos
                                   ? std::string()
                                   : regs.substr( separator+1, nextSeparator-separator-1 );

        if( !lowByte.empty() ){
            eeprom->m_addressL = mcu->getReg( lowByte );
            watchRegNames( lowByte, R_WRITE, eeprom, &McuEeprom::addrWriteL, mcu );
        }
        if( !highByte.empty() ){
            eeprom->m_addressH = mcu->getReg( highByte );
            watchRegNames( highByte, R_WRITE, eeprom, &McuEeprom::addrWriteH, mcu );
    }   }
    setInterrupt( e->attribute("interrupt").toStdString(), eeprom );
}

void McuCreator::createDataBlock( QDomElement* d )
{
    uint16_t datStart = parseUnsignedOrZero( d->attribute("start").toStdString() );
    uint16_t datEnd   = parseUnsignedOrZero( d->attribute("end").toStdString() );
    uint16_t mapTo    = datStart;

    if( datEnd >= mcu->m_ramSize )
    {
        qDebug() << "McuCreator::createDataBlock  ERROR creating DataBlock";
        qDebug() << "dataMemSize  = " << mcu->m_ramSize;
        qDebug() << "dataBlockEnd = " << datEnd;
        return;
    }
    if( d->hasAttribute("mapto") ) mapTo = parseUnsignedOrZero( d->attribute("mapto").toStdString() );

    for( int i=datStart; i<=datEnd; ++i )
    {
        if( mcu->m_addrMap.at(i) == 0xFFFF ) mcu->m_addrMap.at(i) = mapTo; // Don't overwrite previous values
        mapTo++;
    }
    getRegisters( d );
}

void McuCreator::createRegisters( QDomElement* e )
{
    uint16_t regStart = parseUnsignedOrZero( e->attribute("start").toStdString() );
    uint16_t regEnd   = parseUnsignedOrZero( e->attribute("end").toStdString() );
    uint16_t offset   = parseUnsignedOrZero( e->attribute("offset").toStdString() );

    if( regEnd >= mcu->m_ramSize )
    {
        qDebug() << "McuCreator::createRegisters  ERROR creating Registers";
        qDebug() << "dataMemSize  = " << mcu->m_ramSize;
        qDebug() << "RegistersEnd = " << regEnd;
        return;
    }
    if( regStart < mcu->m_regStart ) mcu->m_regStart = regStart;
    if( regEnd   > mcu->m_regEnd )
    {
        mcu->m_regEnd = regEnd;
        mcu->m_regMask.resize( regEnd+1, 0xFF );
    }
    for( int i=regStart; i<=regEnd; ++i )
        if( mcu->m_addrMap.at(i) == 0xFFFF ) mcu->m_addrMap.at(i) = i; // Don't overwrite previous values

    getRegisters( e, offset );
}

void McuCreator::getRegisters( QDomElement* e, uint16_t offset )
{
    std::string stReg;
    if( e->hasAttribute("streg") ) stReg = e->attribute("streg").toStdString();

    QDomNode node = e->firstChild();
    while( !node.isNull() ) // Create Registers
    {
        QDomElement el = node.toElement();

        if( el.tagName() == "register" )
        {
            std::string regName = el.attribute("name").toStdString();
            uint16_t regAddr = parseUnsignedOrZero( el.attribute("addr").toStdString() )+offset;

            if( regAddr >= mcu->m_ramSize )
            {
                qDebug() << "McuCreator::getRegisters  ERROR creating Register"
                         << regName.c_str();
                qDebug() << "dataMemSize  = " << mcu->m_ramSize;
                qDebug() << "Register Address = " << regAddr<<"\n";
            }
            else{
                uint8_t resetVal = parseUnsignedOrZero( el.attribute("reset").toStdString(), 2 );
                std::string wMask = el.attribute("mask").toStdString();
                const std::string bits = el.attribute("bits").toStdString();

                if( !wMask.empty() )
                {
                    if( regAddr >= mcu->m_regMask.size() )
                    {
                        qDebug() << "McuCreator::getRegisters  ERROR creating Register Mask"
                                 << regName.c_str();
                        qDebug() << "regMask Size  = " << mcu->m_regMask.size();
                        qDebug() << "Register Address = " << regAddr<<"\n";
                    }
                    else
                    {
                        uint parsedMask = 0;
                        parseUnsigned( wMask, parsedMask, 2 );
                        mcu->m_regMask.at(regAddr) = parsedMask;
                    }
                }
                mcu->m_addrMap.at(regAddr) = regAddr;

                regInfo_t regInfo = { regAddr, resetVal/*, writeMask*/ };
                mcu->m_regInfo[regName] = regInfo;

                if( !bits.empty() )                      // Create bitMasks
                {
                    std::vector<std::string> bitList;
                    std::size_t start = 0;
                    while( start <= bits.size() )
                    {
                        const std::size_t separator = bits.find( ',', start );
                        bitList.push_back( bits.substr( start, separator == std::string::npos
                                                            ? std::string::npos : separator-start ) );
                        if( separator == std::string::npos ) break;
                        start = separator + 1;
                    }
                    for( std::size_t i=0; i<bitList.size(); ++i )
                    {
                        const std::string& bitName = bitList[i];
                        if( bitName == "0" ) continue;

                        std::size_t aliasStart = 0;
                        while( aliasStart <= bitName.size() ) // Bit name variations: first alias is the preferred bit name
                        {
                            const std::size_t aliasSeparator = bitName.find( '|', aliasStart );
                            const std::string alias = bitName.substr( aliasStart,
                                aliasSeparator == std::string::npos
                                    ? std::string::npos : aliasSeparator-aliasStart );
                            mcu->m_bitMasks[alias] = 1<<i;
                            mcu->m_bitRegs[alias] = regAddr;
                            if( aliasSeparator == std::string::npos ) break;
                            aliasStart = aliasSeparator + 1;
                    }   }
                    if( !stReg.empty() && ( regName == stReg ) ) // Status Register
                    {
                        mcu->m_sregAddr = regAddr;
                        mcu->setStatusBits( bitList );
                    }
                }
            }
        }
        else if( el.tagName() == "mapped" )
        {
            uint16_t regAddr = parseUnsignedOrZero( el.attribute("addr").toStdString() )+offset;
            uint16_t mapTo   = parseUnsignedOrZero( el.attribute("mapto").toStdString() );
            mcu->m_addrMap.at(regAddr) = mapTo;
        }
        node = node.nextSibling();
}   }

void McuCreator::createProgBlock( QDomElement* p )
{
    QDomNode node = p->firstChild();
    while( !node.isNull() )
    {
        QDomElement el = node.toElement();
        if( el.tagName() == "progval" )
        {
            uint16_t addr  = parseUnsignedOrZero( el.attribute("addr").toStdString() );
            uint16_t value = parseUnsignedOrZero( el.attribute("value").toStdString() );

            if( addr >= mcu->m_flashSize )
            {
                qDebug() << "McuCreator::createProgBlock  ERROR writing Program Memory";
                qDebug() << "Address:" << addr << "> PMG End:" << mcu->m_flashSize;
            }
            else mcu->setFlashValue( addr, value );
        }
        node = node.nextSibling();
}   }

void McuCreator::createIntOsc( QDomElement* p )
{
    std::string name = p->attribute("name").toStdString();
    std::string type = p->attribute("type").toStdString();

    McuIntOsc* intOsc = nullptr;
    if( m_core.rfind( "Pic14", 0 ) == 0 ) intOsc = PicIntOsc::createIntOsc( mcu, name, type );
    else if( m_core == "AVR")        intOsc = new AvrIntOsc( mcu, "intOsc");
    else                             intOsc = new McuIntOsc( mcu, "intOsc");

    mcu->m_modules.emplace_back( intOsc );
    mcu->m_intOsc = intOsc;

    setConfigRegs( p, intOsc );

    if( p->hasAttribute("clockpins") )
    {
        const std::string pins = p->attribute("clockpins").toStdString();
        std::size_t start = 0;
        int i = 0;
        while( start <= pins.size() )
        {
            const std::size_t separator = pins.find( ',', start );
            mcu->m_intOsc->setPin( i++, mcu->getMcuPin( pins.substr( start,
                separator == std::string::npos ? std::string::npos : separator-start ) ) );
            if( separator == std::string::npos ) break;
            start = separator + 1;
        }
    }
    if( p->hasAttribute("clockoutpin") )
    {
        mcu->m_intOsc->setPin( 2, mcu->getMcuPin( p->attribute("clockoutpin").toStdString() ) );
    }    
}

void McuCreator::createIoPort( QDomElement* p )
{
    const std::string name = p->attribute("name").toStdString();

    IoPort* port = new IoPort( name );
    mcu->m_ioPorts[name] = port;

    port->createPins( m_mcuComp, p->attribute("pins").toStdString(), 0xFFFFFFFF );
}

void McuCreator::createMcuPort( QDomElement* p )
{
    const std::string portName = p->attribute("name").toStdString();

    McuPort* port;
    if     ( m_core == "AVR" )    port = new AvrPort( mcu, portName );
    else if( m_core == "Pic12" )  port = new PicPort( mcu, portName );
    else if( m_core == "Pic14" )  port = new PicPort( mcu, portName );
    else if( m_core == "Pic14e" ) port = new PicPort( mcu, portName );
    else if( m_core == "8051" )   port = new I51Port( mcu, portName );
    else{
        if( p->hasAttribute("type") && ( p->attribute("type") == "scripted" ))
        {
            port = new ScriptPort( mcu, portName );
            ScriptPort* sPort = (ScriptPort*)port;
            sPort->setScriptFile(
                (m_basePath / std::filesystem::u8path(
                    p->attribute("script").toStdString() )).u8string() );
        }
        else port = new McuPort( mcu, portName );
    }
    mcu->m_mcuPorts[portName] = port;
    mcu->m_modules.emplace_back( port );

    uint32_t pinMask=0xFFFFFFFF;
    if( p->hasAttribute("pinmask") ) pinMask = parseUnsignedOrZero( p->attribute("pinmask").toStdString(), 2 );
    port->createPins( m_mcuComp, p->attribute("pins").toStdString(), pinMask );

    setConfigRegs( p, port );

    if( p->hasAttribute("resetpin") )
        m_mcuComp->m_portRstPin = port->getPin( p->attribute("resetpin").toStdString() );

    std::string Oreg;
    if( p->hasAttribute( "outreg" ) )
    {
        const std::string outRegs = p->attribute( "outreg" ).toStdString();
        std::size_t start = 0;
        while( start <= outRegs.size() )
        {
            const std::size_t separator = outRegs.find( ',', start );
            const std::string outReg = outRegs.substr( start, separator == std::string::npos
                                                            ? std::string::npos : separator-start );
            if( start == 0 ) Oreg = outReg;
            uint16_t addr = mcu->getRegAddress( outReg );
            port->m_outAddr = addr;
            port->m_outReg  = mcu->getReg( outReg );
            watchRegNames( outReg, R_WRITE, port, &McuPort::outChanged, mcu );
            if( separator == std::string::npos ) break;
            start = separator + 1;
    }   }
    if( p->hasAttribute( "inreg" ) ) // Connect to PORT In Register
    {
        std::string inReg = p->attribute( "inreg" ).toStdString();
        uint16_t inAddr = mcu->getRegAddress( inReg );
        port->m_inAddr = inAddr;
        port->m_inReg  = mcu->getReg( inReg );
        if( m_core == "AVR" ) watchRegister( inAddr, R_WRITE, (AvrPort*)port, &AvrPort::pinRegChanged, mcu );
    }
    else if( !Oreg.empty() ) watchRegNames( Oreg, R_READ, port, &McuPort::readPort, mcu ); // No Input register, read pin states

    if( p->hasAttribute( "dirreg" ) ) // Connect to PORT Dir Register
    {
        std::string dirreg = p->attribute( "dirreg" ).toStdString();
        if( !dirreg.empty() && dirreg.front() == '!' )
        {
            port->m_dirInv = true;
            dirreg.erase( 0, 1 );
        }
        uint16_t addr = mcu->getRegAddress( dirreg );
        port->m_dirAddr = addr;
        port->m_dirReg  = mcu->getReg( dirreg );
        watchRegNames( dirreg, R_WRITE, port, &McuPort::dirChanged, mcu );
    }
    if( p->hasAttribute("outmask") ) // Permanent Outputs
    {
        uint outMask = parseUnsignedOrZero( p->attribute("outmask").toStdString(), 2 );
        for( int i=0; i<port->m_numPins; ++i )
            port->m_pins[i]->m_outMask = outMask & 1<<i;
    }
    if( p->hasAttribute("inpmask") ) // Permanent Inputs
    {
        uint inpMask = parseUnsignedOrZero( p->attribute("inpmask").toStdString(), 2 );
        for( int i=0; i<port->m_numPins; ++i )
            port->m_pins[i]->m_inpMask = inpMask & 1<<i;
    }
    if( p->hasAttribute("pullups") )
    {
        std::string pullups = p->attribute( "pullups" ).toStdString();
        uint pullup = 0;
        bool ok = parseUnsigned( pullups, pullup, 2 );
        if( ok ){
            for( int i=0; i<port->m_numPins; ++i )          // Permanent Pullups
                port->m_pins[i]->m_puMask = pullup & 1<<i;
        }else{
            if( mcu->regExist( pullups ) )
                watchRegNames( pullups, R_WRITE, port, &McuPort::setPullups, mcu );
            else{
                if( !pullups.empty() && pullups.front() == '!' ){
                    pullups.erase( 0, 1 );
                    watchBitNames( pullups, R_WRITE, port, &McuPort::clearAllPullups, mcu );
                }
                else watchBitNames( pullups, R_WRITE, port, &McuPort::setAllPullups, mcu );
            }
        }
    }
    if( p->hasAttribute("opencol") ) // OPen Drain
    {
        uint opencol = parseUnsignedOrZero( p->attribute("opencol").toStdString(), 2 );
        for( int i=0; i<port->m_numPins; ++i )
            if( opencol & 1<<i ) port->m_pins[i]->m_openColl = true;
    }
    QDomNode node = p->firstChild();
    while( !node.isNull() )
    {
        QDomElement el = node.toElement();

        if( el.tagName() == "interrupt" )
        {
            setInterrupt( el.attribute("name").toStdString(), port );  // Pin change interrupt

            if( el.hasAttribute("mask") )
            {
                const std::string mask = el.attribute( "mask" ).toStdString();
                char* end = nullptr;
                errno = 0;
                const long parsedBits = std::strtol( mask.c_str(), &end, 2 );
                while( end != mask.c_str() && std::isspace( static_cast<unsigned char>( *end ) ) ) ++end;
                const bool ok = end != mask.c_str() && *end == '\0' && errno != ERANGE
                             && parsedBits >= std::numeric_limits<int>::min()
                             && parsedBits <= std::numeric_limits<int>::max();
                const int bits = ok ? static_cast<int>( parsedBits ) : 0;
                port->rstIntMask( !ok );
                if( ok ) port->setIntMask( bits ); // Hardcode Interrupt to Pin
                else                               // Interrupt controlled by register
                {
                    watchRegNames( mask, R_WRITE, port, &McuPort::intChanged, mcu );
                }
            }
            else if(  el.hasAttribute("bitmask") )
            {
                const std::string bitNames = el.attribute( "bitmask" ).toStdString();
                port->m_intBits = getRegBits( bitNames, mcu );
                watchBitNames( bitNames, R_WRITE, port, &McuPort::intChanged, mcu );
            }
        }
        else if( el.tagName() == "extint" )
        {
            const std::string intName = el.attribute("name").toStdString();
            Interrupt* inte = mcu->m_interrupts.getInterrupt( intName );

            McuPin* pin = port->getPin( el.attribute("pin").toStdString() );
            if( pin ) pin->m_extInt = inte;

            if( el.hasAttribute("configbits") )
            {
                const std::string configBits = el.attribute("configbits").toStdString();
                watchBitNames( configBits, R_WRITE, pin, &McuPin::ConfExtInt, mcu );
                if( pin ) pin->m_extIntBits = getRegBits( configBits, mcu );
        }   }
        node = node.nextSibling();
}   }

void McuCreator::createTimer( QDomElement* t )
{
    McuTimer* timer = nullptr;
    std::string timerName = t->attribute("name").toStdString();
    int type = parseSignedOrZero( t->attribute("type").toStdString() );

    if     ( m_core == "8051" )   timer = new I51Timer( mcu, timerName );
    else if( m_core == "AVR" )    timer = AvrTimer::createTimer( mcu, timerName, type );
    else if( m_core == "Pic12" )  timer = PicTimer::createTimer( mcu, timerName, type );
    else if( m_core == "Pic14" )  timer = PicTimer::createTimer( mcu, timerName, type );
    else if( m_core == "Pic14e" ) timer = PicTimer::createTimer( mcu, timerName, type );

    if( !timer ) { qDebug() << "Error creating Timer" << timerName.c_str(); return; }

    mcu->m_timerList[timerName] = timer;
    mcu->m_modules.emplace_back( timer );

    setConfigRegs( t, timer );

    if( t->hasAttribute("counter") )
    {
        const std::vector<std::string> regs = splitNames( t->attribute("counter").toStdString() );
        const std::string lowByte = regs[0];
        const std::string highByte = regs.size() > 1 ? regs[1] : std::string();

        if( !lowByte.empty() ){
            timer->m_countL = mcu->getReg( lowByte );
            watchRegNames( lowByte, R_WRITE, timer, &McuTimer::countWriteL, mcu );
            watchRegNames( lowByte, R_READ,  timer, &McuTimer::updtCount, mcu );
        }
        if( !highByte.empty() ){
            timer->m_countH = mcu->getReg( highByte );
            watchRegNames( highByte, R_WRITE, timer, &McuTimer::countWriteH, mcu );  // Low byte triggers read/write operations
            watchRegNames( highByte, R_READ,  timer, &McuTimer::updtCount, mcu );
    }   }
    if( t->hasAttribute("enable") )
    {
        const std::string enable = t->attribute("enable").toStdString();
        watchBitNames( enable, R_WRITE, timer, &McuTimer::enable, mcu );
    }

    if( t->hasAttribute("clockpin") )
    {
        const std::string pinNames = t->attribute("clockpin").toStdString();
        std::vector<std::string> pinList;
        std::size_t start = 0;
        while( start <= pinNames.size() )
        {
            const std::size_t separator = pinNames.find( ',', start );
            pinList.push_back( pinNames.substr( start, separator == std::string::npos
                                                      ? std::string::npos : separator-start ) );
            if( separator == std::string::npos ) break;
            start = separator + 1;
        }
        timer->setClockPins( pinList );
    }

    std::string topReg0;
    if( t->hasAttribute("topreg0") ) /// Still done in AvrTimer16bit
    {
        topReg0 = t->attribute("topreg0").toStdString();
        const std::vector<std::string> list = splitNames( topReg0 );

        timer->m_topReg0L = mcu->getReg( list[0] );
        watchRegNames( topReg0, R_WRITE, timer, &McuTimer::topReg0Changed, mcu );

        if( list.size() > 1 ) timer->m_topReg0H = mcu->getReg( list[1] );
    }
    setInterrupt( t->attribute("interrupt").toStdString(), timer );
    setPrescalers( t->attribute("prescalers").toStdString(), timer );
    if( t->hasAttribute("prselect") ) timer->m_prSelBits = getRegBits( t->attribute("prselect"), mcu );

    QDomNode node = t->firstChild();
    while( !node.isNull() )
    {
        QDomElement el = node.toElement();

        if( el.tagName() == "ocunit" )
        {
            const std::string ocName = el.attribute("name").toStdString();
            McuOcUnit* ocUnit = nullptr;
            if     ( m_core == "AVR" ) ocUnit = new AvrOcUnit( mcu, ocName );
            //else if( m_core == "Pic14" ) ocUnit = new PicOcUnit( mcu, el.attribute("name") );
            if( !ocUnit ) { node = node.nextSibling(); continue; }

            timer->addOcUnit( ocUnit );
            ocUnit->m_timer = timer;
            ocUnit->m_ocPin = mcu->getMcuPin( el.attribute("pin").toStdString() );

            const std::vector<std::string> regs = splitNames( el.attribute("ocreg").toStdString() );
            const std::string lowByte = regs[0];
            const std::string highByte = regs.size() > 1 ? regs[1] : std::string();

            if( !lowByte.empty() ){
                uint8_t* ocRegL = mcu->getReg( lowByte );
                ocUnit->m_ocRegL = ocRegL;
                if( topReg0.empty() && ocName.size() && ocName.back() == 'A' ) // OCRA managed in Timer
                {
                    timer->m_topReg0L = ocRegL;
                    watchRegNames( lowByte, R_WRITE, timer, &McuTimer::topReg0Changed, mcu );
                }
                else watchRegNames( lowByte, R_WRITE, ocUnit, &McuOcUnit::ocrWriteL, mcu );
            }
            if( !highByte.empty() ){
                uint8_t* ocRegH = mcu->getReg( highByte );
                ocUnit->m_ocRegH = ocRegH;
                if( ocName.size() && ocName.back() == 'A' ) timer->m_topReg0H = ocRegH;
                /// Low byte triggers red/write operations
                watchRegNames( highByte, R_WRITE, ocUnit, &McuOcUnit::ocrWriteH, mcu );
            }
            if( el.hasAttribute("bits") ) // This doesn't watch register, configure must be called from Timer
            {
                ocUnit->m_configBitsA = getRegBits( el.attribute("bits").toStdString(), mcu );
            }
            else setConfigRegs( &el, ocUnit );

            setInterrupt( el.attribute("interrupt").toStdString(), ocUnit );
        }
        else if( el.tagName() == "icunit" )
        {
            const std::string icName = el.attribute("name").toStdString();
            McuIcUnit* icUnit = nullptr;
            if( m_core == "AVR" ) icUnit = new AvrIcUnit( mcu, icName );
            if( !icUnit ) { node = node.nextSibling(); continue; }

            timer->m_ICunit = icUnit;
            icUnit->m_timer = timer;
            icUnit->m_icPin = mcu->getMcuPin( el.attribute("pin").toStdString() );

            const std::vector<std::string> regs = splitNames( el.attribute("icreg").toStdString() );
            if( !regs.empty() ) icUnit->m_icRegL = mcu->getReg( regs[0] );
            if( !regs.empty() )
                icUnit->m_icRegH = mcu->getReg( regs.size() > 1 ? regs[1] : std::string() );

            if( el.hasAttribute("bits") )
            {
                const std::string configBits = el.attribute("bits").toStdString();
                watchBitNames( configBits, R_WRITE, icUnit, &McuIcUnit::configure, mcu );
            }
            setInterrupt( el.attribute("interrupt").toStdString(), icUnit );
        }
        node = node.nextSibling();
}   }

void McuCreator::createOcm( QDomElement* e )
{
    McuOcm* ocm = nullptr;
    const std::string ocmName = e->attribute("name").toStdString();

    if( m_core == "AVR" ) ocm = new AvrOcm( mcu, ocmName );
    if( !ocm ) return;

    mcu->m_modules.emplace_back( ocm );
    setConfigRegs( e, ocm );

    const std::string ocunits = e->attribute("ocunits").toStdString();
    std::vector<std::string> ocunitList;
    std::size_t start = 0;
    while( start <= ocunits.size() )
    {
        const std::size_t separator = ocunits.find( ',', start );
        ocunitList.push_back( ocunits.substr( start, separator == std::string::npos
                                                    ? std::string::npos : separator-start ) );
        if( separator == std::string::npos ) break;
        start = separator + 1;
    }

    for( int i=0; i<2; i++ )
    {
        const std::string ocunit = i < static_cast<int>( ocunitList.size() )
                                 ? ocunitList[i] : std::string();
        const std::string timerNumber = ocunit.size() > 2 ? ocunit.substr( 2, 1 ) : "";
        McuTimer* timer = mcu->getTimer( "TIMER"+timerNumber );

        McuOcUnit* ocUnit = timer->getOcUnit( ocunit );
        ocUnit->m_ocm = ocm;
        if( i == 0 ) ocm->m_OC1 = ocUnit;
        else         ocm->m_OC2 = ocUnit;
    }
}

void McuCreator::createCcpUnit( QDomElement* c )
{
    PicCcpUnit* ccpUnit = nullptr;
    const std::string name = c->attribute("name").toStdString();
    if     ( m_core == "Pic14" ) ccpUnit = new PicCcpUnit( mcu, name, parseSignedOrZero( c->attribute("type").toStdString() ) );
    else if( m_core == "Pic14e") ccpUnit = new PicCcpUnit( mcu, name, parseSignedOrZero( c->attribute("type").toStdString() ) );
    if( !ccpUnit ) return;

    mcu->m_modules.emplace_back( ccpUnit );

    ccpUnit->setPin( mcu->getMcuPin( c->attribute("pin").toStdString() ) );

    const std::string regs = c->attribute("ccpreg").toStdString();
    const std::size_t separator = regs.find( ',' );
    const std::string lowByte = regs.substr( 0, separator );
    const std::string highByte = separator == std::string::npos
                               ? std::string() : regs.substr( separator + 1 );

    if( !lowByte.empty() ){
        uint8_t* regL = mcu->getReg( lowByte );
        ccpUnit->m_ccpRegL = regL;
        ccpUnit->m_capUnit->m_icRegL = regL;
        watchRegNames( lowByte, R_WRITE, ccpUnit, &PicCcpUnit::ccprWriteL, mcu );
    }
    if( !highByte.empty() ){
        uint8_t* regH = mcu->getReg( highByte );
        ccpUnit->m_ccpRegH = regH;
        ccpUnit->m_capUnit->m_icRegH = regH;
        watchRegNames( highByte, R_WRITE, ccpUnit, &PicCcpUnit::ccprWriteH, mcu );
    }
    setConfigRegs( c, ccpUnit );
    setInterrupt( c->attribute("interrupt").toStdString(), ccpUnit );
}

void McuCreator::createMsspUnit( QDomElement* c )
{
    PicMssp* msspUnit = new PicMssp( mcu, c->attribute("name").toStdString(),
                                     parseSignedOrZero( c->attribute("type").toStdString() ) );

    mcu->m_modules.emplace_back( msspUnit );
    setConfigRegs( c, msspUnit );

    QDomNode node = c->firstChild();
    while( !node.isNull() )
    {
        QDomElement el = node.toElement();
        if     ( el.tagName() == "twi") createTwi( &el );
        else if( el.tagName() == "spi") createSpi( &el );
        node = node.nextSibling();
    }
    msspUnit->m_twiUnit = static_cast<PicTwi*>( m_twi );
    msspUnit->m_spiUnit = static_cast<PicSpi*>( m_spi );
}

void McuCreator::createUsart( QDomElement* u )
{
    const std::string usartName = u->attribute( "name" ).toStdString();
    int number = parseSignedOrZero( u->attribute( "number" ).toStdString() );

    std::string core = m_core;
    if( u->hasAttribute("core") ) core = u->attribute("core").toStdString();

    McuUsart* usartM;
    if     ( core == "8051" )    usartM = new I51Usart( mcu, usartName, number );
    else if( core == "AVR"  )    usartM = new AvrUsart( mcu, usartName, number );
    else if( core == "Pic14")    usartM = new PicUsart( mcu, usartName, number );
    else if( core == "Pic14e")   usartM = new PicUsart( mcu, usartName, number );
    else if( core == "scripted"){
        ScriptUsart* su = new ScriptUsart( mcu, usartName, number );
        usartM = su;
        m_scriptPerif.push_back( su );
    }
    else return;

    mcu->m_transModules.emplace_back( usartM );
    mcu->m_modules.emplace_back( usartM );

    setConfigRegs( u, usartM );
    setInterrupt( u->attribute("interrupt").toStdString(), usartM );

    QDomNode node = u->firstChild();
    while( !node.isNull() )
    {
        QDomElement el = node.toElement();

        if( el.tagName() == "trunit" )
        {
            UartTR* trUnit = nullptr;
            const std::string type = el.attribute( "type" ).toStdString();
            if( type == "tx" )
            {
                trUnit = usartM->m_sender;
                m_txRegName = el.attribute( "register" ).toStdString();
                watchRegNames( m_txRegName, R_WRITE, usartM, &McuUsart::sendByte, mcu );
            }
            else if( type == "rx" )
            {
                trUnit = usartM->m_receiver;
                std::string regName = el.attribute( "register" ).toStdString();
                if( regName.empty() ) regName = m_txRegName; // Tx and rx using the same register
                watchRegNames( regName, R_READ, usartM, &McuUsart::readByte, mcu );
            }
            if( trUnit )
            {
                setConfigRegs( &el, trUnit );

                const std::vector<std::string> pinNames = splitNames( el.attribute( "pin" ).toStdString() );
                std::vector<IoPin*> pinList;
                for( const std::string& pinName : pinNames ) pinList.push_back( mcu->getIoPin( pinName ) );
                trUnit->setPins( pinList );

                if( el.hasAttribute("enable") )
                {
                    const std::string enable = el.attribute( "enable" ).toStdString();
                    watchBitNames( enable, R_WRITE, trUnit, &UartTR::enable, mcu );
                }
                setInterrupt( el.attribute("interrupt").toStdString(), trUnit );
            }
        }
        node = node.nextSibling();
}   }

void McuCreator::createAdc( QDomElement* e )
{
    McuAdc* adc = nullptr;
    const std::string name = e->attribute( "name" ).toStdString();
    int type = parseSignedOrZero( e->attribute("type").toStdString() );

    if     ( m_core == "AVR" )   adc = AvrAdc::createAdc( mcu, name, type );
    else if( m_core == "Pic14")  adc = PicAdc::createAdc( mcu, name, type );
    else if( m_core == "Pic14e") adc = PicAdc::createAdc( mcu, name, type );
    if( !adc ) return;

    mcu->m_modules.emplace_back( adc );

    setConfigRegs( e, adc );

    if( e->hasAttribute("bits") )
    {
        int bits = 0;
        bool ok = parseSigned( e->attribute("bits").toStdString(), bits );
        if( ok ) adc->m_maxValue = pow( 2, bits )-1;
    }
    if( e->hasAttribute("dataregs") )
    {
        const std::vector<std::string> regs = splitNames( e->attribute("dataregs").toStdString() );
        const std::string lowByte = regs[0];
        const std::string highByte = regs.size() > 1 ? regs[1] : std::string();

        if( !lowByte.empty() )  adc->m_ADCL = mcu->getReg( lowByte );
        if( !highByte.empty() ) adc->m_ADCH = mcu->getReg( highByte );
    }
    if( e->hasAttribute("multiplex") )
    {
        const std::string configRegs = e->attribute("multiplex").toStdString();
        watchRegNames( configRegs, R_WRITE, adc, &McuAdc::setChannel, mcu );
    }
    setInterrupt( e->attribute("interrupt").toStdString(), adc );
    setPrescalers( e->attribute("prescalers").toStdString(), adc );

    std::string pinNames = e->attribute("adcpins").toStdString();
    pinNames.erase( std::remove( pinNames.begin(), pinNames.end(), ' ' ), pinNames.end() );
    const std::vector<std::string> pins = splitNames( pinNames );
    for( const std::string& pinName : pins )
    {
        McuPin* pin = mcu->getMcuPin( pinName );
        if( pin ) adc->m_adcPin.emplace_back( pin );
    }
    if( e->hasAttribute("vrefpins") )
    {
        std::string refPinNames = e->attribute("vrefpins").toStdString();
        refPinNames.erase( std::remove( refPinNames.begin(), refPinNames.end(), ' ' ), refPinNames.end() );
        const std::vector<std::string> refPins = splitNames( refPinNames );
        for( const std::string& pinName : refPins )
        {
            McuPin* pin = mcu->getMcuPin( pinName );
            if( pin ) adc->m_refPin.emplace_back( pin );
    }   }
}

void McuCreator::createDac( QDomElement* e )
{
    McuDac* dac = nullptr;
    const std::string dacName = e->attribute( "name" ).toStdString();

    if( m_core == "Pic14e") dac = new PicDac( mcu, dacName );
    else return;

    mcu->m_modules.emplace_back( dac );

    setConfigRegs( e, dac );

    if( e->hasAttribute("dacreg") )
    {
        const std::string dacReg = e->attribute("dacreg").toStdString();
        dac->m_dacReg = mcu->getReg( dacReg );
        watchRegNames( dacReg, R_WRITE, dac, &McuDac::outRegChanged, mcu );
    }
    if( e->hasAttribute("pins") )
    {
        std::string pinNames = e->attribute("pins").toStdString();
        pinNames.erase( std::remove( pinNames.begin(), pinNames.end(), ' ' ), pinNames.end() );
        std::size_t start = 0;
        while( start <= pinNames.size() )
        {
            const std::size_t separator = pinNames.find( ',', start );
            const std::string pinName = pinNames.substr( start, separator == std::string::npos
                                                                  ? std::string::npos : separator-start );
            McuPin* pin = mcu->getMcuPin( pinName );
            if( pin ) dac->m_pins.emplace_back( pin );
            if( separator == std::string::npos ) break;
            start = separator + 1;
    }   }
}

void McuCreator::createAcomp( QDomElement* e )
{
    McuComp* comp = nullptr;
    const std::string name = e->attribute( "name" ).toStdString();
    int type = parseSignedOrZero( e->attribute("type").toStdString() );

    if     ( m_core == "AVR" )    comp = new AvrComp( mcu, name );
    else if( m_core == "Pic12" )  comp = PicComp::createComparator( mcu, name, type );
    else if( m_core == "Pic14" )  comp = PicComp::createComparator( mcu, name, type );
    else if( m_core == "Pic14e" ) comp = PicComp::createComparator( mcu, name, type );
    if( !comp ) return;

    mcu->m_modules.emplace_back( comp );
    mcu->m_comparator = comp;
    setConfigRegs( e, comp );

    const std::string pins = e->attribute( "pins" ).toStdString();
    std::size_t start = 0;
    while( start <= pins.size() )
    {
        const std::size_t separator = pins.find( ',', start );
        const std::string pinName = pins.substr( start, separator == std::string::npos
                                                          ? std::string::npos : separator-start );
        McuPin* pin = mcu->getMcuPin( pinName );
        if( pin ) comp->m_pins.emplace_back( pin );
        if( separator == std::string::npos ) break;
        start = separator + 1;
    }
    setInterrupt( e->attribute("interrupt").toStdString(), comp );
}

void McuCreator::createVref( QDomElement* e )
{
    const std::string vrefName = e->attribute( "name" ).toStdString();
    McuVref* vref = nullptr;
    if     ( m_core == "Pic14" )  vref = new PicVref( mcu, vrefName );
    else if( m_core == "Pic14e" ) vref = new PicVrefE( mcu, vrefName );
    if( !vref ) return;

    mcu->m_modules.emplace_back( vref );
    mcu->m_vrefModule = vref;

    setConfigRegs( e, vref );

    if( e->hasAttribute("pinout") )
        vref->m_pinOut = mcu->getMcuPin( e->attribute("pinout").toStdString() );
}

void McuCreator::createTwi( QDomElement* e )
{
    const std::string twiName = e->attribute( "name" ).toStdString();

    if     ( m_core == "AVR" )  m_twi = new AvrTwi( mcu, twiName );
    else if( m_core == "Pic14") m_twi = new PicTwi( mcu, twiName );
    else if( m_core == "scripted"){
        ScriptTwi* twi = new ScriptTwi( mcu, twiName );
        m_twi = twi;
        m_scriptPerif.push_back( twi );
    }
    else return;

    mcu->m_modules.emplace_back( m_twi );
    mcu->m_transModules.emplace_back( m_twi );

    setConfigRegs( e, m_twi );

    if( e->hasAttribute("dataregs") )
    {
        const std::string dataReg = e->attribute("dataregs").toStdString();
        m_twi->m_dataReg = mcu->getReg( dataReg );
        watchRegNames( dataReg, R_WRITE, m_twi, &McuTwi::writeTwiReg, mcu );
        if( m_core == "Pic14")
            watchRegNames( dataReg, R_READ, m_twi, &McuTwi::readTwiReg, mcu ); //
    }
    if( e->hasAttribute("addressreg") )
    {
        const std::string addrReg = e->attribute("addressreg").toStdString();
        m_twi->m_addrReg = mcu->getReg( addrReg );
        watchRegNames( addrReg, R_WRITE, m_twi, &McuTwi::writeAddrReg, mcu );
    }
    if( e->hasAttribute("statusreg") )
    {
        const std::string statReg = e->attribute("statusreg").toStdString();
        m_twi->m_statReg = mcu->getReg( statReg );
        watchRegNames( statReg, R_WRITE, m_twi, &McuTwi::writeStatus, mcu );
    }
    setInterrupt( e->attribute("interrupt").toStdString(), m_twi );
    setPrescalers( e->attribute("prescalers").toStdString(), m_twi );

    const std::vector<std::string> pins = splitNames( e->attribute("pins").toStdString(), true );
    m_twi->setSdaPin( mcu->getIoPin( valueOrEmpty( pins, 0 ) ) );
    m_twi->setSclPin( mcu->getIoPin( valueOrEmpty( pins, 1 ) ) );
}

void McuCreator::createSpi( QDomElement* e )
{
    const std::string spiName = e->attribute( "name" ).toStdString();

    if     ( m_core == "AVR" )  m_spi = new AvrSpi( mcu, spiName );
    else if( m_core == "Pic14") m_spi = new PicSpi( mcu, spiName );
    else if( m_core == "scripted"){
        ScriptSpi* su = new ScriptSpi( mcu, spiName );
        m_spi = su;
        m_scriptPerif.push_back( su );
    }
    else return;

    mcu->m_modules.emplace_back( m_spi );
    mcu->m_transModules.emplace_back( m_spi );

    setConfigRegs( e, m_spi );

    if( e->hasAttribute("dataregs") )
    {
        const std::string dataReg = e->attribute("dataregs").toStdString();
        m_spi->m_dataReg = mcu->getReg( dataReg );
        watchRegNames( dataReg, R_WRITE, m_spi, &McuSpi::writeSpiReg, mcu );
    }
    if( e->hasAttribute("statusreg") )
    {
        const std::string statReg = e->attribute("statusreg").toStdString();
        m_spi->m_statReg = mcu->getReg( statReg );
        watchRegNames( statReg, R_WRITE, m_spi, &McuSpi::writeStatus, mcu );
    }
    setInterrupt(  e->attribute("interrupt").toStdString() , m_spi );
    setPrescalers( e->attribute("prescalers").toStdString(), m_spi );

    const std::vector<std::string> pins = splitNames( e->attribute("pins").toStdString(), true );
    m_spi->setMosiPin( mcu->getIoPin( valueOrEmpty( pins, 0 ) ) );
    m_spi->setMisoPin( mcu->getIoPin( valueOrEmpty( pins, 1 ) ) );
    m_spi->setSckPin(  mcu->getIoPin( valueOrEmpty( pins, 2 ) ) );
    m_spi->setSsPin(   mcu->getIoPin( valueOrEmpty( pins, 3 ) ) );
}

void McuCreator::createTcp( QDomElement* e )
{
    const std::string name = e->attribute( "name" ).toStdString();

    if( m_core == "scripted"){
        ScriptTcp* su = new ScriptTcp( mcu, name );
        m_scriptPerif.push_back( su );
        mcu->m_transModules.emplace_back( su );
        /// mcu->m_modules.emplace_back( su );
    }
    else return;
}

void McuCreator::createUsi( QDomElement* e )
{
    const std::string usiName = e->attribute( "name" ).toStdString();
    AvrUsi* usi = nullptr;
    if( m_core == "AVR" ) usi = new AvrUsi( mcu, usiName );
    else return;

    mcu->m_modules.emplace_back( usi );

    setConfigRegs( e, usi );

    /*    if(  e->hasAttribute("dataregs") )
    {
        const std::string dataReg = e->attribute("dataregs").toStdString();
        usi->m_dataReg = mcu->getReg( dataReg );
        watchRegNames( dataReg, R_WRITE, usi, &AvrUsi::writeSpiReg, mcu );
    }
    if(  e->hasAttribute("statusreg") )
    {
        const std::string statReg = e->attribute("statusreg").toStdString();
        usi->m_statusReg = mcu->getReg( statReg );
        watchRegNames( statReg, R_WRITE, usi, &AvrUsi::writeStatus, mcu );
    }*/

    setInterrupt( e->attribute("interrupt").toStdString() , usi );
    usi->m_startInte = mcu->m_interrupts.getInterrupt( "USISTA" );

    usi->setPins( e->attribute("pins").toStdString() );
}

void McuCreator::createWdt( QDomElement* e )
{
    const std::string name = e->attribute( "name" ).toStdString();
    int type = parseSignedOrZero( e->attribute("type").toStdString() );
    McuWdt* wdt = nullptr;
    if     ( m_core == "AVR" )   wdt = AvrWdt::createWdt( mcu, name, type );
    else if( m_core == "Pic12" ) wdt = PicWdt::createWdt( mcu, name, type );
    else if( m_core == "Pic14" ) wdt = PicWdt::createWdt( mcu, name, type );
    else if( m_core == "Pic14e") wdt = PicWdt::createWdt( mcu, name, type );

    if( !wdt ) return;

    mcu->m_modules.emplace_back( wdt );
    mcu->m_wdt = wdt;

    setConfigRegs( e, wdt );
    setInterrupt( e->attribute("interrupt").toStdString(), wdt );
    setPrescalers( e->attribute("prescalers").toStdString(), wdt );
}

void McuCreator::createSleep( QDomElement* e )
{
    const std::string sleepName = e->attribute( "name" ).toStdString();
    McuSleep* sleep;
    if     ( m_core == "AVR"  ) sleep = new AvrSleep( mcu, sleepName );
    else if( m_core == "Pic14") sleep = new PicSleep( mcu, sleepName );
    else return;

    mcu->m_modules.emplace_back( sleep );
    mcu->m_sleepModule = sleep;

    setConfigRegs( e, sleep );
}

void McuCreator::createDisplay( QDomElement* e )
{
    const std::string name = e->attribute("name").toStdString();

    int width  = parseSignedOrZero( e->attribute("width").toStdString() );
    int height = parseSignedOrZero( e->attribute("height").toStdString() );

    DisplayArea* display = nullptr;
    if( m_core == "scripted" )
    {
        ScriptDisplay* d = new ScriptDisplay( width, height, name );
        m_scriptPerif.push_back( d );
        display = d;
    }
    else display = new DisplayArea( width, height, name, nullptr );

    if( e->hasAttribute("scale") ){
        double scale = parseDoubleOrZero( e->attribute("scale").toStdString() );
        display->setMonitorScale( scale );
    }
    if( e->hasAttribute("monitorscale") ){
        double scale = parseDoubleOrZero( e->attribute("monitorscale").toStdString() );
        display->setMonitorScale( scale );
    }
    if( e->hasAttribute("margins") ) m_mcuComp->setMargins( e->attribute("margins") );

    bool embed = e->attribute("embeed") == "true";
    display->setEmbed( embed );
    if( embed ) m_mcuComp->setBackData( display->getBackData() ); // Display in Package
    else        m_displays.push_back( display );                  // Display in Mcu Monitor
}

void McuCreator::createStack( QDomElement* s )
{
    const std::string spRegs = s->attribute("spreg").toStdString();
    const std::size_t separator = spRegs.find( ',' );
    mcu->m_cpu->m_spl = mcu->getReg( spRegs.substr( 0, separator ) );
    if( separator != std::string::npos )
        mcu->m_cpu->m_sph = mcu->getReg( spRegs.substr( separator + 1 ) );

    const std::string inc = s->attribute("increment").toStdString();

    mcu->m_cpu->m_spPre = inc.find( "pre" ) != std::string::npos;
    mcu->m_cpu->m_spInc = inc.find( "inc" ) != std::string::npos ? 1:-1;
}

void McuCreator::createInterrupts( QDomElement* i )
{
    const std::string enable = i->attribute("enable").toStdString();
    if( !enable.empty() )
    {
        mcu->m_interrupts.m_enGlobalFlag = getRegBits( enable, mcu );
        watchBitNames( enable, R_WRITE, mcu, &eMcu::enableInterrupts, mcu );
    }
    QDomNode node = i->firstChild();
    while( !node.isNull() )
    {
        QDomElement el = node.toElement();
        if( el.tagName() == "interrupt" ) createInterrupt( &el );
        node = node.nextSibling();
}   }

void McuCreator::createInterrupt( QDomElement* el )
{
    const std::string intName = el->attribute("name").toStdString();
    if( intName.empty() ) return;

    uint parsedVector = 0;
    parseUnsigned( el->attribute("vector").toStdString(), parsedVector );
    uint16_t intVector = static_cast<uint16_t>( parsedVector );

    Interrupt* iv = nullptr;
    //if     ( m_core == "8051" )  iv = I51Interrupt::getInterrupt( intName, intVector, mcu );
    //else if( m_core == "AVR" )   iv = AVRInterrupt::getInterrupt( intName, intVector, mcu );
    if     ( m_core == "Pic14" ) iv = new PicInterrupt( intName, intVector, mcu );
    else if( m_core == "Pic14e") iv = new Pic14eInterrupt( intName, intVector, mcu );
    else                         iv = new Interrupt( intName, intVector, mcu );
    if( !iv ) return;

    mcu->m_interrupts.m_intList[intName] = iv;
    iv->m_interrupts = &(mcu->m_interrupts);

    const std::string enable = el->attribute("enable").toStdString();
    if( !enable.empty() ) watchBitNames( enable, R_WRITE, iv, &Interrupt::enableFlag, mcu );

    const std::string intFlag = el->attribute("flag").toStdString();
    auto flagMask = mcu->m_bitMasks.find( intFlag );
    iv->m_flagMask = flagMask == mcu->m_bitMasks.end() ? 0 : flagMask->second;
    auto flagReg = mcu->m_bitRegs.find( intFlag );
    iv->m_flagReg = flagReg == mcu->m_bitRegs.end() ? 0 : flagReg->second;

    const std::string intPrio = el->attribute("priority").toStdString();
    uint parsedPrio = 0;
    bool ok = parseUnsigned( intPrio, parsedPrio );
    uint8_t prio = static_cast<uint8_t>( parsedPrio );

    if( ok ) iv->setPriority( prio );
    else     watchBitNames( intPrio, R_WRITE, iv, &Interrupt::setPriority, mcu );

    if( m_core != "AVR" ) /// TODO find a generic way
    {
        watchBitNames( intFlag, R_WRITE, iv, &Interrupt::flagCleared, mcu );
    }
    if( el->hasAttribute("clear") ) // If clear="1" Clear flag by writting 1 to it
    {
        uint parsed = 0;
        parseUnsigned( el->attribute("clear").toStdString(), parsed, 10 );
        uint8_t val = static_cast<uint8_t>( parsed );
        if( val ) watchRegister( iv->m_flagReg, R_WRITE, iv, &Interrupt::writeFlag, mcu );
    }
    if( el->hasAttribute("autoclear") ) // If autoclear="0" deactivate autoclear
    {
        uint parsed = 0;
        parseUnsigned( el->attribute("autoclear").toStdString(), parsed, 10 );
        uint8_t val = static_cast<uint8_t>( parsed );
        if( val ) iv->m_autoClear = true;
        else      iv->m_autoClear = false;
    }
    if( el->hasAttribute("pin") )
    {
        iv->m_intPin = mcu->getIoPin( el->attribute("pin").toStdString() );
    }
    if( el->hasAttribute("wakeup") )
    {
        uint wakeup = 0;
        parseUnsigned( el->attribute("wakeup").toStdString(), wakeup, 2 );
        iv->m_wakeup = wakeup;
}   }

void McuCreator::setInterrupt( std::string intName, McuModule* module )
{
    if( intName.empty() ) return;
    Interrupt* inte = mcu->m_interrupts.getInterrupt( intName );
    if( !inte ) qDebug() << "    Error: Interrupt not found: " << intName.c_str() << Qt::endl;
    module->setInterrupt( inte );
}

void McuCreator::setConfigRegs( QDomElement* u, McuModule* module )
{
    if( u->hasAttribute("configregsA") )
    {
        const std::string regs = u->attribute("configregsA").toStdString();
        watchRegNames( regs, R_WRITE, module, &McuModule::configureA, mcu );
    }
    if( u->hasAttribute("configregsB") )
    {
        const std::string regs = u->attribute("configregsB").toStdString();
        watchRegNames( regs, R_WRITE, module, &McuModule::configureB, mcu );
    }
    if( u->hasAttribute("configregsC") )
    {
        const std::string regs = u->attribute("configregsC").toStdString();
        watchRegNames( regs, R_WRITE, module, &McuModule::configureC, mcu );
    }
    if( u->hasAttribute("configbitsA") )
    {
        const std::string configBits = u->attribute("configbitsA").toStdString();
        watchBitNames( configBits, R_WRITE, module, &McuModule::configureA, mcu );
        module->m_configBitsA = getRegBits( configBits, mcu );
    }
    if( u->hasAttribute("configbitsB") )
    {
        const std::string configBits = u->attribute("configbitsB").toStdString();
        watchBitNames( configBits, R_WRITE, module, &McuModule::configureB, mcu );
        module->m_configBitsB = getRegBits( configBits, mcu );
    }
    if( u->hasAttribute("configbitsC") )
    {
        const std::string configBits = u->attribute("configbitsC").toStdString();
        watchBitNames( configBits, R_WRITE, module, &McuModule::configureC, mcu );
        module->m_configBitsC = getRegBits( configBits, mcu );
}   }

void McuCreator::setPrescalers( std::string pr, McuPrescaled* module )
{
    if( pr.empty() ) return;
    pr.erase( std::remove( pr.begin(), pr.end(), ' ' ), pr.end() );
    module->m_prescList.clear();

    std::size_t start = 0;
    while( start <= pr.size() )
    {
        std::size_t separator = pr.find( ',', start );
        std::string prStr = pr.substr( start, separator == std::string::npos
                                              ? std::string::npos : separator-start );
        uint prVal;
        if     ( prStr == "EXT_F" ) prVal = 0x8000; // Ext clock, falling edge
        else if( prStr == "EXT_R" ) prVal = 0x8001; // Ext clock, rising edge
        else
        {
            std::istringstream value( prStr );
            value >> prVal;
            if( value.fail() ) prVal = 0;
            else if( !value.eof() )
            {
                value >> std::ws;
                if( !value.eof() ) prVal = 0;
            }
        }
        module->m_prescList.emplace_back( prVal );

        if( separator == std::string::npos ) break;
        start = separator + 1;
    }
}
