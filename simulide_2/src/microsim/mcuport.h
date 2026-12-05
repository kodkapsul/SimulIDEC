/***************************************************************************
 *   Copyright (C) 2020 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>
#include <vector>

#include "mcumodule.h"
#include "mcupin.h"

class Mcu;
class eMcu;
class McuPin;
class Component;

class McuPort : public McuModule
{
        friend class McuCreator;
        friend class McuPorts;

    public:
        McuPort( eMcu* mcu, std::string name );
        template<typename String>
        McuPort( eMcu* mcu, const String& name )
            : McuPort( mcu, simulator::toStdString( name ) ) {}
        ~McuPort();

        virtual void reset() override;
        virtual void pinChanged( uint8_t pinMask, uint8_t val );

        void setPullups( uint8_t puMask );
        void setAllPullups( uint8_t val );
        void clearAllPullups( uint8_t val );

        McuPin* getPinN( uint8_t i );
        McuPin* getPin( std::string pinName );
        template<typename String>
        McuPin* getPin( const String& pinName )
        { return getPin( simulator::toStdString( pinName ) ); }

        std::string name() { return m_name; }

        virtual void outChanged( uint8_t val );
        virtual void dirChanged( uint8_t val );

        void intChanged( uint8_t val );
        void setIntMask( uint8_t val) { m_intMask = val; }
        void rstIntMask( bool rst) { m_rstIntMask = rst; }

        virtual void readPort( uint8_t );

        void controlPort( bool outCtrl, bool dirCtrl ); // Direct control
        void setDirection( uint val );       // Direct control over pins
        void setOutState( uint val );        // Direct control over pins
        uint getInpState();                  // Direct control over pins
        void setPinMode( pinMode_t mode );   // Direct control over pins

        //uint16_t getOutAddr() { return m_outAddr; }
        //uint16_t getInAddr() { return m_inAddr; }

 static std::vector<std::string> registerScript( asIScriptEngine* engine );

    protected:
        void createPins( Mcu* mcuComp, std::string pins, uint32_t pinMask );
        template<typename String>
        void createPins( Mcu* mcuComp, const String& pins, uint32_t pinMask )
        { createPins( mcuComp, simulator::toStdString( pins ), pinMask ); }
        virtual McuPin* createPin( int i, std::string id, Component* mcu );

        std::string m_shortName;

        std::vector<McuPin*> m_pins;
        uint8_t m_numPins;
        uint8_t m_pinState;

        regBits_t m_intBits;
        uint8_t m_intMask;

        bool m_dirInv;
        bool m_rstIntMask;

        uint8_t* m_outReg; // Pointer to m_ram[m_outAddr]
        uint8_t* m_inReg;  // Pointer to m_ram[m_inAddr]
        uint8_t* m_dirReg; // Pointer to m_ram[m_dirAddr]

        uint16_t m_outAddr;
        uint16_t m_inAddr;
        uint16_t m_dirAddr;
};
