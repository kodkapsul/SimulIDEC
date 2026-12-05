/***************************************************************************
 *   Copyright (C) 2020 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <filesystem>
#include <string>
#include <vector>

class Mcu;
class eMcu;
class Component;
class QDomElement;
class McuPrescaled;
class McuModule;
class Interrupt;
class McuTwi;
class McuSpi;
class ScriptPerif;
class DisplayArea;

class McuCreator
{
    public:

        static int createMcu( Mcu* mcuComp, std::string name );

    private:
        static int  processFile( std::string fileName );
        static void createProgMem( uint32_t size );
        static void createDataMem( uint32_t size );
        static void createRomMem( uint32_t size );
        static void createEeprom( QDomElement* e );
        static void createCfgWord( QDomElement* e );
        static void createDataBlock( QDomElement* d );
        static void createRegisters( QDomElement* e );
        static void getRegisters( QDomElement* e, uint16_t offset=0 );
        static void createProgBlock( QDomElement* p );
        static void createInterrupts( QDomElement* i );
        static void createIntOsc( QDomElement* p );
        static void createMcuPort( QDomElement* p );
        static void createIoPort( QDomElement* p );
        static void createTimer( QDomElement* t );
        static void createOcm( QDomElement* e );
        static void createCcpUnit( QDomElement* c );
        static void createMsspUnit( QDomElement* c );
        static void createUsart( QDomElement* u );
        static void createTwi( QDomElement* e );
        static void createSpi( QDomElement* e );
        static void createTcp( QDomElement* e );
        static void createUsi( QDomElement* e );
        static void createAdc( QDomElement* e );
        static void createDac( QDomElement* e );
        static void createAcomp( QDomElement* e );
        static void createVref( QDomElement* e );
        static void createWdt( QDomElement* e );
        static void createSleep( QDomElement* e );
        static void createDisplay( QDomElement* e );
        static void createStack( QDomElement* s );
        static void createInterrupt( QDomElement* el );
        static void setInterrupt( std::string intName, McuModule* module );
        static void setConfigRegs( QDomElement* u, McuModule* module );
        static void setPrescalers( std::string pr, McuPrescaled* module );

        static std::string m_CompName;
        static std::filesystem::path m_basePath;
        static std::string m_core;
        static std::string m_txRegName;

        static bool m_newStack;
        static QDomElement m_stackEl;
        static Mcu* m_mcuComp;
        static eMcu* mcu;

        static McuTwi* m_twi;
        static McuSpi* m_spi;
        static std::vector<DisplayArea*> m_displays;

        static bool m_console;

        static std::vector<ScriptPerif*> m_scriptPerif;
};
