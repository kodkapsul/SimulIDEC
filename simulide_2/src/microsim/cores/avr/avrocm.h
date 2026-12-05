/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>

#include "mcuocm.h"

class AvrOcm : public McuOcm
{
    friend class McuCreator;

    public:
        AvrOcm( eMcu* mcu, std::string name);
        ~AvrOcm();

        virtual void configureA( uint8_t newVal ) override;

    protected:
        virtual void OutputOcm() override;
};
