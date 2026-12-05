/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "mcuport.h"


class AvrPort : public McuPort
{
    public:
        AvrPort( eMcu* mcu, std::string name );
        template<typename String>
        AvrPort( eMcu* mcu, const String& name )
            : AvrPort( mcu, simulator::toStdString( name ) ) {}
        ~AvrPort();

        void pinRegChanged( uint8_t newPIN );

    protected:
        virtual McuPin* createPin( int i, std::string id, Component* mcu ) override;
};
