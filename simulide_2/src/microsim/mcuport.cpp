/***************************************************************************
 *   Copyright (C) 2020 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <limits>

#include "mcuport.h"
//#include "mcupin.h"
#include "mcu.h"
#include "e_mcu.h"
#include "mcuinterrupts.h"
#include "datautils.h"

McuPort::McuPort( eMcu* mcu, std::string name )
       : McuModule( mcu, name )
{
    m_numPins = 0;

    m_shortName = "P"+lastNameCharacter();

    m_outReg = nullptr;
    m_dirReg = nullptr;
    m_inReg  = nullptr;

    m_intMask = 0;
    m_outAddr = 0;
    m_inAddr  = 0;
    m_dirAddr = 0;
    m_dirInv  = false;
    m_rstIntMask = true;
}
McuPort::~McuPort(){}

void McuPort::reset()
{
    m_pinState = 0;
    if( m_rstIntMask ) m_intMask = 0;
    /// for( McuPin* pin : m_pins ) pin->reset();
}

void McuPort::pinChanged( uint8_t pinMask, uint8_t val ) // Pin number in pinMask
{
    uint8_t pinState = (m_pinState & ~pinMask) | (val & pinMask);

    if( pinState == m_pinState ) return;
    m_pinState = pinState;

    if( (m_intMask & pinMask) && m_interrupt ) m_interrupt->raise(); // Pin change interrupt

    if( m_sleeping ) return;
    if( m_inAddr ) *m_inReg = m_pinState; //m_mcu->writeReg( m_inAddr, m_pinState, false ); // Write to RAM
}

void McuPort::outChanged( uint8_t val )
{
    uint8_t changed = *m_outReg ^ val; // See which Pins have actually changed
    if( changed == 0 ) return;
    *m_outReg = val;

    for( int i=0; i<m_numPins; ++i ){
        if( changed & (1<<i) ) m_pins[i]->setPortState( val & (1<<i) ); // Pin changed
}   }

void McuPort::dirChanged( uint8_t val )
{
    uint8_t changed = *m_dirReg ^ val;  // See which Pins have actually changed
    if( changed == 0 ) return;

    if( m_dirInv ) val = ~val;   // defaul: 1 for outputs, inverted: 0 for outputs (PICs)

    for( int i=0; i<m_numPins; ++i ){
        if( changed & 1<<i) m_pins[i]->setDirection( val & (1<<i) ); // Pin changed
}   }

void McuPort::readPort( uint8_t )
{
    if( m_inAddr ) *m_inReg = getInpState();
}

void McuPort::intChanged( uint8_t val )
{
    if( m_intBits.reg ) m_intMask = getRegBitsVal( val, m_intBits );
    else                m_intMask = val;
}
// Direct Control---------------------------------------------------

void McuPort::controlPort( bool outCtrl, bool dirCtrl )
{
    for( int i=0; i<m_numPins; ++i )
        m_pins[i]->controlPin( outCtrl, dirCtrl );
}

void McuPort::setDirection( uint val )
{
    for( int i=0; i<m_numPins; ++i )
        m_pins[i]->setDirection( val & (1<<i) );
}

void McuPort::setOutState( uint val )
{
    for( int i=0; i<m_numPins; ++i )
    {
        bool state = (val & 1<<i) > 0;
        if( state != m_pins[i]->getOutState() )
            m_pins[i]->setOutState( state );
    }
}

uint McuPort::getInpState()
{
    uint data = 0;
    for( int i=0; i<m_numPins; ++i )
        if( m_pins[i] && m_pins[i]->getInpState() ) data |= (1 << i);
    return data;
}

void McuPort::setPinMode( pinMode_t mode )
{
    for( int i=0; i<m_numPins; ++i ) m_pins[i]->setPinMode( mode );
}
//-------------------------------------------------------------------

void McuPort::setPullups( uint8_t puMask )
{
    for( int i=0; i<m_numPins; ++i )
        if( m_pins[i] ) m_pins[i]->setPullup( (puMask & 1<<i) ? 1e5 : 0 );
}

void McuPort::setAllPullups( uint8_t val )
{
    uint8_t puMask = val ? 255 : 0;
    setPullups( puMask );
}

void McuPort::clearAllPullups( uint8_t val )
{
    uint8_t puMask = val ? 0 : 255;
    setPullups( puMask );
}

void McuPort::createPins( Mcu* mcuComp, std::string pins, uint32_t pinMask )
{
    const std::size_t first = pins.find_first_not_of( " \t\n\r\f\v" );
    const std::string number = first == std::string::npos
                             ? std::string()
                             : pins.substr( first, pins.find_last_not_of( " \t\n\r\f\v" )-first+1 );
    char* end = nullptr;
    errno = 0;
    const unsigned long pinCount = std::strtoul( number.c_str(), &end, 0 );
    const bool isPinCount = end != number.c_str() && *end == '\0'
                         && errno != ERANGE
                         && pinCount <= std::numeric_limits<uint32_t>::max();
    m_numPins = isPinCount ? static_cast<uint8_t>( pinCount ) : 0;
    if( m_numPins )
    {
        m_pins.resize( m_numPins );

        for( int i=0; i<m_numPins; ++i )
        {
            if( pinMask & 1<<i )
            {
                const std::string id = simulator::toStdString( mcuComp->getUid() )
                                     +"-"+m_name+std::to_string( i );
                m_pins[i] = createPin( i, id, mcuComp );
            }
        }
    }else{
        std::size_t start = 0;
        while( start <= pins.size() )
        {
            const std::size_t separator = pins.find( ',', start );
            const std::string pinName = pins.substr( start, separator == std::string::npos
                                                            ? std::string::npos : separator-start );
            if( !pinName.empty() )
            {
                const std::string id = simulator::toStdString( mcuComp->getUid() )
                                     +"-"+m_name+pinName;
                McuPin* pin = createPin( m_numPins, id, mcuComp );
                m_pins.emplace_back( pin );
                m_numPins++;
            }
            if( separator == std::string::npos ) break;
            start = separator + 1;
        }
    }
}

McuPin* McuPort::createPin( int i, std::string id, Component* mcu )
{
    return new McuPin( this, i, id, mcu );
}

McuPin* McuPort::getPinN( uint8_t i )
{
    if( i >= m_pins.size() ) return nullptr;
    return m_pins[i];
}

McuPin* McuPort::getPin( std::string pinName )
{
    const auto startsWith = []( const std::string& value, const std::string& prefix )
    { return value.compare( 0, prefix.size(), prefix ) == 0; };
    const auto removeAll = []( std::string value, const std::string& part )
    {
        if( part.empty() ) return value;
        std::size_t position = 0;
        while( (position = value.find( part, position )) != std::string::npos )
            value.erase( position, part.size() );
        return value;
    };

    if( startsWith( pinName, m_name ) || startsWith( pinName, m_shortName ) )
    {
        std::string pinId = removeAll( removeAll( pinName, m_name ), m_shortName );
        char* end = nullptr;
        errno = 0;
        long pinNumber = std::strtol( pinId.c_str(), &end, 10 );
        if( end == pinId.c_str() || errno == ERANGE ) pinNumber = 0;
        while( *end && std::isspace( static_cast<unsigned char>( *end ) ) ) ++end;
        if( *end != '\0' || pinNumber < std::numeric_limits<int>::min()
                          || pinNumber > std::numeric_limits<int>::max() )
            pinNumber = 0;
        return getPinN( static_cast<uint8_t>( static_cast<int>( pinNumber ) ) );
    }else{
        for( McuPin* mcuPin : m_pins )
        {
            if( !mcuPin ) continue;
            std::string pid = simulator::toStdString( mcuPin->pinId() );
            const std::size_t separator = pid.rfind( '-' );
            pid = pid.substr( separator == std::string::npos ? 0 : separator+1 );
            pid = removeAll( pid, m_name );
            if( pid == pinName ) return mcuPin;
        }
    }
    //if( !pin )
    //    qDebug() << "ERROR: McuPort::getPin NULL Pin:"<< pinName;
    return nullptr;
}

// ---- Script Engine -------------------
#include "angelscript.h"
std::vector<std::string> McuPort::registerScript( asIScriptEngine* engine )
{
    std::vector<std::string> memberList;
    engine->RegisterObjectType("McuPort", 0, asOBJ_REF | asOBJ_NOCOUNT );

    memberList.emplace_back( "controlPort( bool outCtrl, bool dirCtrl )" );
    engine->RegisterObjectMethod("McuPort", "void controlPort( bool o, bool d )"
                                   , asMETHODPR( McuPort, controlPort, (bool, bool), void)
                                   , asCALL_THISCALL );

    memberList.emplace_back( "setDirection( uint direction )" );
    engine->RegisterObjectMethod("McuPort", "void setDirection( uint d )"
                                   , asMETHODPR( McuPort, setDirection, (uint), void)
                                   , asCALL_THISCALL );

    memberList.emplace_back( "getInpState()" );
    engine->RegisterObjectMethod("McuPort", "uint getInpState()"
                                   , asMETHODPR( McuPort, getInpState, (), uint)
                                   , asCALL_THISCALL );

    memberList.emplace_back( "setOutState( uint state )" );
    engine->RegisterObjectMethod("McuPort", "void setOutState(uint s)"
                                   , asMETHODPR( McuPort, setOutState, (uint), void)
                                   , asCALL_THISCALL );

    return memberList;
}
