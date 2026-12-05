/***************************************************************************
 *   Copyright (C) 2018 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>
#include <vector>

class MemTable;
class eMcu;

class MemData
{
    public:
        MemData();
        ~MemData();

        static bool loadData( std::vector<int>* toData, bool resize=false, int bits=8 );
        static void saveData( const std::vector<int>* data, int bits=8 );

        static bool loadFile( std::vector<int>* toData, QString file, bool resize, int bits, eMcu* eMcu=nullptr );
        static bool loadDat( std::vector<int>* toData, QString file, bool resize );
        static bool loadHex( std::vector<int>* toData, QString file, bool resize, int bits );
        static bool loadBin( std::vector<int>* toData, QString file, bool resize, int bits );

        static std::string getMem( const std::vector<int>* data );
        static void setMem( std::vector<int>* data, const std::string& serialized );

        virtual void showTable( int dataSize=256, int wordBytes=1 );

    protected:
        MemTable* m_memTable;
        static eMcu* m_eMcu;

};
