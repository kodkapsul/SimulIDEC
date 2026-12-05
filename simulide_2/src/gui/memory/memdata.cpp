/***************************************************************************
 *   Copyright (C) 2018 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <array>
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include <QTranslator>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>

#include "mainwindow.h"
#include "memdata.h"
#include "memtable.h"
#include "simulator.h"
#include "circuitwidget.h"
#include "circuit.h"
#include "mcuconfigword.h"
#include "e_mcu.h"
#include "utils.h"

eMcu* MemData::m_eMcu = nullptr;

namespace
{
int parseHexValue( const std::string& line, std::size_t start, std::size_t length )
{
    if( start >= line.size() ) return 0;
    std::string text = line.substr( start, length );
    char* end = nullptr;
    long value = std::strtol( text.c_str(), &end, 16 );
    if( end == text.c_str() || *end != '\0' ) return 0;
    return static_cast<int>( value );
}

std::vector<std::string> fileToStdStringList( const QString& fileName, const QString& caller )
{
    const std::string contents = fileToString( fileName, caller ).toStdString();
    std::vector<std::string> lines;
    std::size_t lineStart = 0;

    while( true )
    {
        std::size_t lineEnd = contents.find( '\n', lineStart );
        if( lineEnd == std::string::npos )
        {
            lines.push_back( contents.substr( lineStart ) );
            break;
        }
        lines.push_back( contents.substr( lineStart, lineEnd-lineStart ) );
        lineStart = lineEnd+1;
    }

    return lines;
}
}

MemData::MemData()
{
    m_memTable = nullptr;
}
MemData::~MemData()
{
    if( !m_memTable ) return;

    m_memTable->setParent( nullptr );
    m_memTable->deleteLater();
}

void MemData::showTable( int dataSize, int wordBytes )
{
    if( !m_memTable )
    {
        m_memTable = new MemTable( CircuitWidget::self(), dataSize, wordBytes );
        m_memTable->setWindowFlags( Qt::Window | Qt::WindowTitleHint | Qt::Tool
                                  | Qt::WindowSystemMenuHint | Qt::WindowCloseButtonHint );
    }
    m_memTable->show();
}

bool MemData::loadData( std::vector<int>* toData, bool resize, int bits )
{
    Simulator::self()->pauseSim();

    QString dir = changeExt( Circuit::self()->getFilePath(), ".data" );
    QString fileName = QFileDialog::getOpenFileName( nullptr,
                                                    "MemData::loadData", dir,
                       simulideTr( "MemData", "All files (*.*);;.data (*.data);;.bin (*.bin)"));

    if( fileName.isEmpty() ) return false; // User cancels loading

    bool ok = loadFile( toData, fileName, resize, bits );
    Simulator::self()->resumeSim();
    return ok;
}

void MemData::saveData( const std::vector<int>* data, int bits )
{
    Simulator::self()->pauseSim();

    QString dir = changeExt( Circuit::self()->getFilePath(), ".data" );

    QString fileName = QFileDialog::getSaveFileName( MainWindow::self(),
                       simulideTr( "MemData", "Save Data" ), dir,
                       simulideTr( "MemData", "All files (*.*);;.data (*.data);;.bin (*.bin)"));

    if( fileName.isEmpty() ) return; // User cancels saving

    QFile outFile( fileName );
    int bytes = (bits+7)/8;
    int i = 0;

    if( fileName.endsWith(".data") )
    {
        std::string output;
        for( int val : *data )
        {
            std::string sval = std::to_string( val );
            while( sval.length() < 4) sval.insert( sval.begin(), ' ' );
            output += sval;

            if( i == 15 ) { output += "\n"; i = 0; }
            else          { output += ",";  i++;  }
        }
        if( !outFile.open( QFile::WriteOnly | QFile::Text ) )
        {
             QMessageBox::warning(nullptr, "MemData::saveData",
             simulideTr( "MemData", "Cannot write file %1:\n%2.").arg(fileName).arg(outFile.errorString()));
        }else{
            outFile.write( output.data(), static_cast<qint64>( output.size() ) );
            outFile.close();
    }   }
    else                          // Binary Format
    {
        if( !outFile.open( QFile::WriteOnly ) )
        {
              QMessageBox::warning(nullptr, "MemData::saveData",
              simulideTr( "MemData", "Cannot write file %1:\n%2.").arg(fileName).arg(outFile.errorString()));
        }else{
            for( int val : *data ){
                for( int by=0; by<bytes; by++ ) // Separate bytes little-endian
                {
                    char byte = val & 0xFF;
                    val >>= 8;
                    outFile.write( &byte, 1 );
            }   }
            outFile.close();
    }   }
    Simulator::self()->resumeSim();
}

bool MemData::loadFile( std::vector<int>* toData, QString file, bool resize, int bits, eMcu* eMcu )
{
    m_eMcu = eMcu;
    if( eMcu ) return loadHex( toData, file, resize, bits ); // MCUs file must be hex format

    if( resize ) toData->resize( 1 );

    QString ext = getFileExt( file ).toLower();

    bool ok = false;
    if     ( ext == ".data" ) ok = loadDat( toData, file, resize );
    else if( ext == ".hex"
          || ext == ".ihx" )  ok = loadHex( toData, file, resize, bits ); // Intel Hex Format
    else                      ok = loadBin( toData, file, resize, bits ); // Binary Format

    m_eMcu = nullptr;
    return ok;
}

bool MemData::loadDat( std::vector<int>* toData, QString file, bool resize )
{
    std::vector<std::string> lines = fileToStdStringList( file, "MemData::loadTxt" );

    int addr = 0;
    int dataEnd = static_cast<int>( toData->size() )-1;

    for( std::string line : lines )
    {
        line.erase( std::remove( line.begin(), line.end(), '\t' ), line.end() );
        line.erase( std::remove( line.begin(), line.end(), ' ' ), line.end() );
        if( line.empty() ) continue;

        std::vector<std::string> words;
        std::istringstream wordStream( line );
        std::string word;
        while( std::getline( wordStream, word, ',' ) )
        {
            if( !word.empty() ) words.push_back( word );
        }

        std::size_t wordIndex = 0;
        while( wordIndex < words.size() )
        {
            std::istringstream valueStream( words[wordIndex++] );
            int data = 0;
            if( !(valueStream >> data) ) continue;
            valueStream >> std::ws;
            if( !valueStream.eof() ) continue;

            if( resize ){
                dataEnd++;
                toData->resize( dataEnd+1 );
            }
            if( addr > dataEnd ) break;
            (*toData)[addr] = data;
            addr++;
        }
        if( wordIndex < words.size() && ( addr > dataEnd ) )
        {
            qDebug() << "\nMemData::loadDat: Data doesn't fit in Memory"<<dataEnd<<"\n";
            return false;
    }   }
    return true;
}

bool MemData::loadHex( std::vector<int>* toData, QString file, bool resize, int bits )
{
    qDebug() <<"Loading hex file:\n"<<file<<"\n";
    std::vector<std::string> lineList = fileToStdStringList( file, "MemData::loadHex" );

    int nLine = 0;
    int addr;
    int addrBase = 0;
    int nBytes;
    int type;
    int checksum;
    int hiByte;
    uint16_t data;
    int dataEnd = static_cast<int>( toData->size() )-1;
    int WordSize = bits/8;

    for( std::string line : lineList )
    {
        line.erase( std::remove( line.begin(), line.end(), ' ' ), line.end() );
        checksum = 0;
        if( line.empty() ) continue;

        if( line.front() != ':' ){
            qDebug() << "    Error: Wrong Start code at line "+QString::number(nLine);
            return false;
        }
        line.erase( 0, 1 );

        nBytes = parseHexValue( line, 0, 2 );
        int lineSize = 2+4+2+nBytes*2+2;
        if( static_cast<int>( line.size() ) != lineSize ){
            qDebug() << "    Error: Wrong line size at line "+QString::number(nLine);
            return false;
        }
        checksum += nBytes;

        addr = addrBase+parseHexValue( line, 2, 4 );
        addr /= WordSize;
        checksum += parseHexValue( line, 2, 2 );
        checksum += parseHexValue( line, 4, 2 );

        type = parseHexValue( line, 6, 2 );
        if     ( type == 1 ) return true; // Reached End Of File
        else if( type == 2 );             // Extended Segment Address
        else if( type == 4 );             // Extended Linear Address
        else if( type != 0 )
        {
            qDebug() <<"    Warning: Not supported Record type:"<<type<<"at line"<<QString::number(nLine);
            continue;
        }
        checksum += type;
        int i;
        for( i=8; i<8+nBytes*2; i+=2*WordSize )
        {
            data = parseHexValue( line, i, 2 );
            checksum += data;

            if( WordSize == 2 ){
                hiByte = parseHexValue( line, i+2, 2 );
                data += (hiByte<<8);
                checksum += hiByte;
            }
            if( type == 2 )
            {
                addrBase = parseHexValue( line, 8, 4 )*16;
                qDebug() <<"    Extended Segment Address:"<< "0x"+QString::number( addrBase, 16 ).toUpper();
                continue;
            }
            if( type == 4 )
            {
                addrBase = parseHexValue( line, 8, 4 )<<16;
                qDebug() <<"    Extended Linear Address:"<< "0x"+QString::number( addrBase, 16 ).toUpper();
                continue;
            }
            if( resize ){
                dataEnd++;
                toData->resize( dataEnd+1 );
            }
            //qDebug()<< "MemData::loadHex"<<addrBase/WordSize<< addr <<data;
            if( addr > dataEnd ){
                bool ok = false;
                if( m_eMcu ) ok = m_eMcu->setCfgWord( addr, data );
                if( !ok )
                {
                    qDebug() << "    Warning: PGM End reached at Line"<<QString::number( nLine )
                             <<"\n    Address:"<<"0x"+QString::number( addr, 16 )<<"> PMG End:"<<"0x"+QString::number( dataEnd, 16 ).toUpper()
                             <<"\n    TODO: Config word ??"<<"\n";
                    return true;
                }
            }
            else (*toData)[addr] = data;
            addr++;
        }
        checksum += parseHexValue( line, i, 2 );
        if( checksum & 0xFF ){
            qDebug() << "    Error: CheckSum Error at line "+QString::number(nLine+1);
            return false;
        }
        nLine++;
    }
    qDebug() << "    Error: No End Of File reached";
    return false;
}

bool MemData::loadBin( std::vector<int>* toData, QString file, bool resize, int bits )
{
    int wordBytes = (bits+7)/8;
    int dataEnd = static_cast<int>( toData->size() )-1;

    QFile inFile( file );
    if( !inFile.open( QFile::ReadOnly ) )
    {
        qDebug() << "MemData::loadData Error: Cannot read file"
                 << Qt::endl << file << Qt::endl << inFile.errorString();
        return false;
    }

    std::vector<uint8_t> fileBytes;
    std::array<char, 4096> buffer;
    while( true )
    {
        qint64 count = inFile.read( buffer.data(), static_cast<qint64>( buffer.size() ) );
        if( count < 0 )
        {
            qDebug() << "MemData::loadData Error: Cannot read file"
                     << Qt::endl << file << Qt::endl << inFile.errorString();
            return false;
        }
        if( count == 0 ) break;
        for( qint64 i=0; i<count; ++i )
            fileBytes.push_back( static_cast<uint8_t>( buffer[static_cast<std::size_t>( i )] ) );
    }

    int memSize = static_cast<int>( fileBytes.size()/static_cast<std::size_t>( wordBytes ) );

    if( resize )
    {
        dataEnd = memSize-1;
        toData->resize( memSize );
    }
    for( int i=0; i<memSize; i++ )
    {
        if( i > dataEnd ){
            qDebug() << "\nMemData::loadBin: Data doesn't fit in Memory"<<dataEnd<<"\n";
            return false;
        }
        int data = 0;
        for( int by=0; by<wordBytes; by++ )  // Join bytes little-endian
        {
            uint8_t val = fileBytes[static_cast<std::size_t>( i*wordBytes+by )];
            data |= val << 8*by;
        }
        (*toData)[i] = data;
    }
    return true;
}

std::string MemData::getMem( const std::vector<int>* data )
{
    std::size_t size = data->size();
    while( size > 0 && data->at( size-1 ) == 0 ) --size;

    std::string serialized;
    for( std::size_t i=0; i<size; ++i )
    {
        serialized += std::to_string( data->at( i ) );
        serialized += ',';
    }
    return serialized;
}

void MemData::setMem( std::vector<int>* data, const std::string& serialized )
{
    if( serialized.empty() ) return;

    std::size_t start = 0;
    int i = 0;
    while( start <= serialized.size() )
    {
        if( i >= static_cast<int>( data->size() ) ) break;
        std::size_t end = serialized.find( ',', start );
        std::string token = serialized.substr( start, end == std::string::npos
                                                          ? std::string::npos
                                                          : end-start );
        std::istringstream valueStream( token );
        int value = 0;
        if( valueStream >> value )
        {
            valueStream >> std::ws;
            if( !valueStream.eof() ) value = 0;
        }
        (*data)[static_cast<std::size_t>( i )] = value;
        i++;

        if( end == std::string::npos ) break;
        start = end+1;
    }
}
