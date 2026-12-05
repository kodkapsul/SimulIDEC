/***************************************************************************
 *   Copyright (C) 2023 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include "e_iou.h"
#include "cpu8bits.h"
#include "ioport.h"
#include "watcher.h"

eIou::eIou( Mcu* comp, std::string id )
    : eElement( id )
{
    m_component = comp;

    m_cpu     = nullptr;
    m_clkPin  = nullptr;
}
eIou::~eIou(){}

IoPort* eIou::getIoPort( std::string name )
{
    auto port = m_ioPorts.find( name );
    return port == m_ioPorts.end() ? nullptr : port->second;
}

IoPin* eIou::getIoPin( std::string pinName )
{
    if( pinName.empty() ) return nullptr;
    IoPin* pin = nullptr;

    for( const auto& ioPort : m_ioPorts )
    {
        pin = ioPort.second->getPin( QString::fromStdString( pinName ) );
        if( pin ) break;
    }
    return pin;
}
