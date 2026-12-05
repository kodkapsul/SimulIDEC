/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "mcuport.h"

class I51Port : public McuPort
{
    public:
        I51Port( eMcu* mcu, std::string name );
        template<typename String>
        I51Port( eMcu* mcu, const String& name )
            : I51Port( mcu, simulator::toStdString( name ) ) {}
        ~I51Port();

        virtual void reset() override;

        virtual void readPort( uint8_t ) override;

    protected:
        virtual McuPin* createPin( int i, std::string id, Component* mcu ) override;
};
