/***************************************************************************
 *   Copyright (C) 2022 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <algorithm>
#include <QString>
#include <cstdio>
#include <sstream>

#include "scriptbase.h"
#include "scriptstdstring.h"
#include "scriptarray.h"
#include "circuitwidget.h"
#include "mainwindow.h"
#include "utils.h"
#include "asdebugger.h"

void ScriptBase::MessageCallback( const asSMessageInfo* msg )
{
    if( !msg ) return;

    const char* type = " ERROR ";
    if     ( msg->type == asMSGTYPE_WARNING     ) type = " WARNING ";
    else if( msg->type == asMSGTYPE_INFORMATION ) type = " INFO ";

    const std::string section = msg->section ? msg->section : "";
    const std::string message = msg->message ? msg->message : "";
    std::string deb = section+" line: "+std::to_string( msg->row )
                     +" "+std::to_string( msg->col )+type+message;
    deb.erase( std::remove( deb.begin(), deb.end(), '\n' ), deb.end() );
    QString qtDebug = QString::fromStdString( deb );

    if( m_debugger )
    {
        m_debugger->outPane()->appendLine( qtDebug );
        if     ( msg->type == asMSGTYPE_ERROR   ) m_debugger->scriptError( msg->row );
        else if( msg->type == asMSGTYPE_WARNING ) m_debugger->scriptWarning( msg->row );
    }
    else CircuitWidget::self()->simDebugMessage( qtDebug );
}

void print( std::string &msg )
{
    std::fprintf( stderr, "%s\n", msg.c_str() );
}

ScriptBase::ScriptBase( const std::string& name )
          : eElement( name )
{
    m_aEngine  = nullptr;
    m_asModule = nullptr;
    m_context  = nullptr;
    m_debugger = nullptr;
    m_jit      = nullptr;

    m_scriptFile = "script";

    m_aEngine = asCreateScriptEngine();
    if( !m_aEngine )
    {
        std::fprintf( stderr, "ScriptBase: Failed to create script engine.\n" );
        return;
    }

    m_context = m_aEngine->CreateContext();
    if( !m_context )
    {
        std::fprintf( stderr, "ScriptBase: Failed to create the context.\n" );
        return;
    }

    m_aEngine->SetEngineProperty( asEP_AUTO_GARBAGE_COLLECT   , false );
    m_aEngine->SetEngineProperty( asEP_BUILD_WITHOUT_LINE_CUES, true );

    //m_aEngine->SetMessageCallback( asFUNCTION( MessageCallback ), 0, asCALL_CDECL );
    m_aEngine->SetMessageCallback(asMETHOD( ScriptBase, MessageCallback ), this, asCALL_THISCALL);
    RegisterStdString( m_aEngine );
    RegisterScriptArray( m_aEngine, true );

    m_aEngine->RegisterGlobalFunction("void print(const string &in)", asFUNCTION(print), asCALL_CDECL);

#ifdef __x86_64__
    m_jit = new asCJITCompiler( JIT_NO_SUSPEND | JIT_SYSCALL_NO_ERRORS );
    m_aEngine->SetEngineProperty( asEP_INCLUDE_JIT_INSTRUCTIONS, 1 );
    m_aEngine->SetJITCompiler( m_jit );
#endif
}

ScriptBase::~ScriptBase()
{
    if( m_aEngine )
        m_aEngine->GarbageCollect( asGC_FULL_CYCLE );  // Automatic garbage collection is disabled, doing it manually

    if( m_context ) m_context->Release();
    if( m_aEngine ) m_aEngine->ShutDownAndRelease();
#ifdef __x86_64__
    if( m_jit ) delete m_jit;
#endif
}

void ScriptBase::setScriptFile( const std::string& scriptFile, bool compile )
{
    std::filesystem::path path = std::filesystem::u8path( scriptFile );
    std::error_code error;
    path = std::filesystem::absolute( path, error );
    if( error )
    {
        std::fprintf( stderr, "ScriptBase::setScriptFile: Cannot resolve '%s'\n",
                      scriptFile.c_str() );
        return;
    }

    m_scriptFile = path.u8string();
    m_scriptFolder = path.parent_path();
    setScript( fileToString( m_scriptFile, "ScriptBase::setScriptFile" ) );
    if( compile ) compileScript();
}

void ScriptBase::setScript( const std::string& script )
{
    m_script = script;
}

int ScriptBase::compileScript()
{
    if( !m_aEngine ) return -1;

    m_aEngine->GarbageCollect( asGC_FULL_CYCLE );
    m_asModule = m_aEngine->GetModule( 0, asGM_ALWAYS_CREATE );

    int r = compileSection( m_scriptFile, m_script );
    if( r < 0 ) return -1;

    r = m_asModule->Build();
    if( r < 0 )
    {
        std::fprintf( stderr, "%s ScriptBase::compileScript Error\n", m_elmId.c_str() );
        return -1;
    }

    return 0;
}

int ScriptBase::compileSection( const std::string& scriptFile, const std::string& text )
{
    int ok = 0;

    std::string output;
    std::istringstream input( text );
    std::string line;
    while( std::getline( input, line ) )
    {
        const std::size_t include = line.find("#include");
        if( include != std::string::npos )
        {
            std::string file = line.substr( include + 8 );
            file.erase( std::remove( file.begin(), file.end(), ' ' ), file.end() );

            if( !file.empty() && file.front() == '"' )
            {
                file.erase( 0, 1 );
                const std::size_t end = file.find('"');
                if( end != std::string::npos ) file.resize( end );
                file = (m_scriptFolder / std::filesystem::u8path( file )).u8string();
            }
            else if( !file.empty() && file.front() == '<' )
            {
                file.erase( 0, 1 );
                const std::size_t end = file.find('>');
                if( end != std::string::npos ) file.resize( end );
                const std::filesystem::path library = std::filesystem::u8path(
                    MainWindow::self()->getDataFilePath("scriptlib").toStdString() );
                file = (library / std::filesystem::u8path( file )).u8string();
            }
            line = fileToString( file, "ScriptBase::compileScript" );
            int r = compileSection( file, line );
            if( r < 0 ) ok = r;
            line.clear();
        }
        output += line;
        output += '\n';
    }

    int r = m_asModule->AddScriptSection( scriptFile.c_str(), output.data(), output.size() );
    if( r < 0 )
    {
        std::fprintf( stderr, "ScriptBase::compileSection: AddScriptSection() failed\n" );
        return -1;
    }

    return ok;
}

int ScriptBase::callFunction0( asIScriptFunction* func, asIScriptContext* context )
{
    if( !func || !context ) return asERROR;
    const int result = context->Prepare( func );
    if( result < 0 ) return result;
    return context->Execute();
}

void ScriptBase::callFunction( asIScriptFunction* func )
{
    if( !func || !m_context ) return;
    prepare( func );
    execute();
}

void ScriptBase::execute()
{
    if( !m_context )
    {
        m_status = asERROR;
        return;
    }
    m_status = m_context->Execute();
    if( m_status != asEXECUTION_FINISHED ) printError( m_context );
}

void ScriptBase::printError( asIScriptContext* context ) // The execution didn't finish as we had planned. Determine why.
{
    if( !context ) return;
    if( m_status == asEXECUTION_ABORTED )
        std::fprintf( stderr, "The script was aborted before it could finish. Probably it timed out.\n" );
    else if( m_status == asEXECUTION_EXCEPTION )
    {
        std::fprintf( stderr, "The script ended with an exception.\n" );

        // Write some information about the script exception
        asIScriptFunction* func = m_context->GetExceptionFunction();
        std::fprintf( stderr, "line: %d\ndesc: %s\n",
                      context->GetExceptionLineNumber(), context->GetExceptionString() );
        if( func )
            std::fprintf( stderr, "func: %s\nmodl: %s\nsect: %s\n",
                          func->GetDeclaration(), func->GetModuleName(),
                          func->GetScriptSectionName() );
    }
    else std::fprintf( stderr, "The script ended for some unforeseen reason: %d\n", m_status );
}
