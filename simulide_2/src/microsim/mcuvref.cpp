/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <algorithm>

#include "mcuvref.h"
#include "e_mcu.h"

McuVref::McuVref( eMcu* mcu, std::string name )
       : McuModule( mcu, name )
       , eElement( mcu->getId()+"-"+name )
{
    m_pinOut = nullptr;
}
McuVref::~McuVref(){}

void McuVref::initialize()
{
    m_enabled = false;
    m_mode = 0;
    m_vref = 0;
    //setMode( 0 );
}

/*void McuVref::setMode( uint8_t mode )
{
    m_mode = mode;
}*/

void McuVref::addCallBack( McuModule* mod, bool call ) // Add Modules to be called at Interrupt raise
{
    if( call )
    { if( std::find( m_callBacks.begin(), m_callBacks.end(), mod ) == m_callBacks.end() ) m_callBacks.push_back( mod ); }
    else m_callBacks.erase( std::remove( m_callBacks.begin(), m_callBacks.end(), mod ), m_callBacks.end() );
}
