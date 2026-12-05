/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>
#include <vector>

#include "mcumodule.h"
#include "e-element.h"

class McuPin;

class McuVref : public McuModule, public eElement
{
        friend class McuCreator;

    public:
        McuVref( eMcu* mcu, std::string name );
        ~McuVref();

        virtual void initialize() override;

        //double getVref() { return m_vref; }

        void addCallBack( McuModule* mod, bool call );

    protected:
        //virtual void setMode( uint8_t mode );

        bool m_enabled;
        uint8_t m_mode;

        double m_vref;

        McuPin* m_pinOut;

        std::vector<McuModule*> m_callBacks;
};
