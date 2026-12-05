/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <cctype>

#include "avricunit.h"
#include "datautils.h"
#include "e_mcu.h"
#include "mcupin.h"
#include "mcutimer.h"
#include "mcuinterrupts.h"

AvrIcUnit::AvrIcUnit( eMcu* mcu, std::string name )
         : McuIcUnit( mcu, name )
{
    std::string n = lastNameCharacter();
    bool ok = false;
    ok = n.size() == 1 && std::isdigit( static_cast<unsigned char>( n.front() ) );
    if( !ok ) n = "";

    m_ICbits = getRegBits("ICES"+n+",ICNC"+n, mcu );
}
AvrIcUnit::~AvrIcUnit( ){}

void AvrIcUnit::configure( uint8_t val ) // ICES,ICNC
{
    uint8_t ICbits = getRegBitsVal( val, m_ICbits );
    m_fallingEdge = (ICbits & 1) == 0;

    /// TODO INCN
}
