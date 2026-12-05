/***************************************************************************
 *   Copyright (C) 2026                                                   *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>

namespace simulator
{
    inline std::string toStdString( const std::string& value )
    { return value; }

    inline std::string toStdString( const char* value )
    { return value; }

    template<typename String>
    auto toStdString( const String& value ) -> decltype( value.toStdString() )
    { return value.toStdString(); }
}
