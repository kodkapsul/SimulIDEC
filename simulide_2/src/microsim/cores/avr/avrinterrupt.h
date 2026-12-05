/***************************************************************************
 *   Copyright (C) 2020 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "mcuinterrupts.h"
#include "mcutypes.h"

class AVRInterrupt : public Interrupt
{
    public:
        AVRInterrupt( std::string name, uint16_t vector, eMcu* mcu );
        template<typename String>
        AVRInterrupt( const String& name, uint16_t vector, eMcu* mcu )
            : AVRInterrupt( simulator::toStdString( name ), vector, mcu ) {}
        ~AVRInterrupt();

 static Interrupt* getInterrupt( std::string name, uint16_t vector, eMcu* mcu );
        template<typename String>
 static Interrupt* getInterrupt( const String& name, uint16_t vector, eMcu* mcu )
 { return getInterrupt( simulator::toStdString( name ), vector, mcu ); }

        //virtual void execute() override;
        //virtual void exitInt() override;

    private:
        //regBits_t m_I;
};
