/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "mcuport.h"

class Mcu;
class eMcu;
class McuPin;
class Component;

class PicPort : public McuPort
{
    public:
        PicPort( eMcu* mcu, std::string name );
        template<typename String>
        PicPort( eMcu* mcu, const String& name )
            : PicPort( mcu, simulator::toStdString( name ) ) {}
        ~PicPort();

        virtual void configureA( uint8_t newANSEL ) override;

        virtual void outChanged( uint8_t val ) override;
        virtual void readPort( uint8_t ) override;

    protected:
        virtual McuPin* createPin( int i, std::string id, Component* mcu ) override;
};
