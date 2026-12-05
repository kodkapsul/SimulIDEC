/***************************************************************************
 *   Copyright (C) 2023 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <cstdio>
#include <cstring>

#include "scriptdisplay.h"
#include "scriptarray.h"
#include "scriptcpu.h"

ScriptDisplay::ScriptDisplay( int w, int h, const std::string& name )
             : DisplayArea( w, h, name, nullptr )
             , ScriptPerif( name )
{
    m_clear = nullptr;

    m_type = "Display";

    m_methods = {
        "setWidth( int pixels )", "setHeight( int pixels )", "setBackground( int RGB )",
        "setPixel( uint x, uint y, int RGB )", "setData( array<array<int>> &data )",
        "void fillData( int data )", "setPalette( array<int> &data )", "setBGR( bool b )",
        "drawLine( int x0, int y0, int x1, int y1, int color )", "clear()"
    };
}

ScriptDisplay::~ScriptDisplay(){}

std::vector<std::string> ScriptDisplay::registerScript( ScriptCpu* cpu )
{
    m_scriptCpu = cpu;

    asIScriptEngine* engine = cpu->engine();

    asITypeInfo* info = engine->GetTypeInfoByName("Display"); // Check if "Display is already registered
    if( !info && !registerScriptMethods( engine ) ) return {};

    std::string display = "Display "+m_perifName; // Type name
    const int result = engine->RegisterGlobalProperty( display.c_str(), this );
    if( result < 0 )
    {
        std::fprintf( stderr,
                      "ScriptDisplay::registerScript: Cannot register property '%s' (code %d)\n",
                      display.c_str(), result );
        return {};
    }

    return m_methods;
}

bool ScriptDisplay::registerScriptMethods( asIScriptEngine* engine ) // Static: register Object type and methods only once
{
    int result = engine->RegisterObjectType("Display", 0, asOBJ_REF | asOBJ_NOCOUNT );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void setWidth(int w)"
                                            , asMETHODPR( ScriptDisplay, setWidth, (uint), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void setHeight(int h)"
                                            , asMETHODPR( ScriptDisplay, setHeight, (uint), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void setBackground(int b)"
                                            , asMETHODPR( ScriptDisplay, setBackground, (int), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void setPixel(uint x, uint y, int color)"
                                            , asMETHODPR( ScriptDisplay, setPixel, (uint,uint,int), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void drawLine( int x0, int y0, int x1, int y1, int color )"
                                            , asMETHODPR( ScriptDisplay, drawLine, (int,int,int,int,int), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void setData( array<array<int>> &data )"
                                            , asMETHODPR( ScriptDisplay, setData, (CScriptArray*), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void fillData( int data )"
                                            , asMETHODPR( ScriptDisplay, fillData, (int), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void setPalette( array<int> &data )"
                                            , asMETHODPR( ScriptDisplay, setPalette, (CScriptArray*), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void clear()"
                                            , asMETHODPR( ScriptDisplay, clear, (), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;

    result = engine->RegisterObjectMethod("Display", "void setBGR(bool b)"
                                            , asMETHODPR( ScriptDisplay, setBGR, (bool), void)
                                            , asCALL_THISCALL );
    if( result < 0 ) goto registerError;
    return true;

registerError:
    std::fprintf( stderr,
                  "ScriptDisplay::registerScriptMethods: Registration failed (code %d)\n",
                  result );
    return false;
}

void ScriptDisplay::startScript()
{
    asIScriptEngine* aEngine = m_scriptCpu->engine();

    m_clear = aEngine->GetModule(0)->GetFunctionByDecl("void clear()");
}

void ScriptDisplay::initialize()
{
    if( m_clear ) m_scriptCpu->callFunction( m_clear );
}

void ScriptDisplay::setPalette( CScriptArray* p )
{
    if( !p || p->GetElementTypeId() != asTYPEID_INT32 ) return;

    std::vector<int> palette;
    palette.reserve( p->GetSize() );
    for( asUINT x=0; x<p->GetSize(); x++ )
    {
        void* item = p->At( x );
        if( !item ) return;
        palette.push_back( *static_cast<int*>( item ) );
    }
    m_palette.swap( palette );
}

void ScriptDisplay::setData( CScriptArray* data )
{
    if( !data || data->IsEmpty() ) return;

    asITypeInfo* ti = data->GetArrayObjectType();
    if( !ti || std::strcmp( ti->GetName(), "array" ) != 0 ) return;

    const asUINT width = data->GetSize();
    CScriptArray* firstColumn = static_cast<CScriptArray*>( data->At( 0 ) );
    if( !firstColumn || firstColumn->IsEmpty() ) return;
    const asUINT height = firstColumn->GetSize();

    for( asUINT x=0; x<width; x++ )
    {
        CScriptArray* column = static_cast<CScriptArray*>( data->At( x ) );
        if( !column || column->GetElementTypeId() != asTYPEID_INT32
            || column->GetSize() != height ) return;
    }

    for( asUINT x=0; x<width; x++ )
    {
        CScriptArray* column = static_cast<CScriptArray*>( data->At( x ) );
        for( asUINT y=0; y<height; y++ )
        {
            int color = 0;
            void* item = column->At( y );
            if( !item ) return;
            const int value = *static_cast<int*>( item );
            if( value < 0 ) continue;
            if( static_cast<std::size_t>( value ) < m_palette.size() )
                color = m_palette.at( static_cast<std::size_t>( value ) );
            else color = value;
            setPixel( x, y, color );
        }
    }
}
