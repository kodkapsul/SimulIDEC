/***************************************************************************
 *   Copyright (C) 2020 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "mcuinterrupts.h"
#include "mcutypes.h"

class PicInterrupt : public Interrupt
{
    public:
        PicInterrupt( std::string name, uint16_t vector, eMcu* mcu );
        template<typename String>
        PicInterrupt( const String& name, uint16_t vector, eMcu* mcu )
            : PicInterrupt( simulator::toStdString( name ), vector, mcu ) {}
        ~PicInterrupt();

        //virtual void execute() override;
        //virtual void exitInt() override;

    private:
        //regBits_t m_GIE;
};
