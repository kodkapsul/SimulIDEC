/***************************************************************************
 *   Copyright (C) 2012 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>
#include <vector>

#include "stdstring.h"

class ePin;

class eElement
{
    public:
        eElement( std::string id );
        template<typename String>
        eElement( const String& id ) : eElement( simulator::toStdString( id ) ) {}
        virtual ~eElement();

        virtual void initialize(){;}
        virtual void stamp(){;}

        virtual void runEvent(){;}
        virtual void voltChanged(){;}

        virtual void setNumEpins( int n );

        virtual ePin* getEpin( int num );
        virtual void setEpin( int num, ePin* pin );

        std::string getId(){ return m_elmId; }

        void pauseEvents();
        void resumeEvents();

        static constexpr double cero_doub = 1e-9;
        static constexpr double low_imp   = 1e-7;
        static constexpr double high_imp  = 1e7;

        // Simulator engine
        eElement* nextChanged;
        bool added;

        eElement* nextEvent;
        uint64_t eventTime;

    protected:
        uint64_t m_pendingTime;

        std::vector<ePin*> m_ePin;

        std::string m_elmId;

        bool m_changed;
        double m_step;
};
