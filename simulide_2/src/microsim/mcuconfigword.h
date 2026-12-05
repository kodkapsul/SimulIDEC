/***************************************************************************
 *   Copyright (C) 2023 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>
#include <unordered_map>

#include "stdstring.h"

class eMcu;

class ConfigWord
{
        friend class McuCreator;
    public:
        ConfigWord( eMcu* mcu, std::string name );
        template<typename String>
        ConfigWord( eMcu* mcu, const String& name )
            : ConfigWord( mcu, simulator::toStdString( name ) ) {}
        ~ConfigWord();

        virtual bool setCfgWord( uint16_t addr, uint16_t data );
        uint16_t getCfgWord( uint16_t addr=0 );

    protected:
        std::string m_name;
        eMcu*   m_mcu;

        std::unordered_map<uint16_t, uint16_t> m_cfgWords; // Config words
};
