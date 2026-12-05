/***************************************************************************
 *   Copyright (C) 2020 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/
#pragma once

#include "picinterrupt.h"

class Pic14eInterrupt : public PicInterrupt
{
    public:
        Pic14eInterrupt( std::string name, uint16_t vector, eMcu* mcu );
        template<typename String>
        Pic14eInterrupt( const String& name, uint16_t vector, eMcu* mcu )
            : Pic14eInterrupt( simulator::toStdString( name ), vector, mcu ) {}
        ~Pic14eInterrupt();

        virtual void execute() override;
        virtual void exitInt() override;

    protected:
        uint8_t* m_wReg;
        uint8_t* m_status;
        uint8_t* m_bsr;
        uint8_t* m_pclath;

        uint8_t m_wRegSaved;
        uint8_t m_statusSaved;
        uint8_t m_bsrSaved;
        uint8_t m_pclathSaved;
};
