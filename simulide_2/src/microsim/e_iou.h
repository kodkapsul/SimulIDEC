/***************************************************************************
 *   Copyright (C) 2023 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>
#include <unordered_map>

#include "e-element.h"

class CoreBase;
class Cpu8bits;
class Mcu;
class IoPort;
class IoPin;

class eIou : public eElement
{
    public:
        eIou( Mcu* comp, std::string id );
        ~eIou();

        void reset();

        IoPort* getIoPort( std::string name );
        IoPin*  getIoPin( std::string pinName );

        Mcu* component() { return m_component; }
        Cpu8bits* cpu()   { return m_cpu; }

    protected:
        Mcu* m_component;

        Cpu8bits* m_cpu;

        IoPin*  m_clkPin;

        std::unordered_map<std::string, IoPort*> m_ioPorts;
};
