/***************************************************************************
 *   Copyright (C) 2022 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <filesystem>
#include <string>

#include "angelscript.h"
#include "as_jit.h"

#include "e-element.h"

class asDebugger;
class asCJITCompiler;

class ScriptBase : public eElement
{
    public:
        ScriptBase( const std::string& name );
        ~ScriptBase();

        void MessageCallback( const asSMessageInfo* msg );

        virtual int compileScript();

        void setScriptFile( const std::string& scriptFile, bool compile=true );
        void setScript( const std::string& script );

        asIScriptEngine*  engine()  { return m_aEngine; }
        asIScriptContext* context() { return m_context; }

        void callFunction( asIScriptFunction* func );
        int callFunction0( asIScriptFunction* func, asIScriptContext* context );
        inline void prepare( asIScriptFunction* func ) { m_context->Prepare( func ); }
        void execute();
        int getExeStatus() { return m_status; }

        void setDebugger( asDebugger* d ) { m_debugger = d; }

    protected:
        void printError( asIScriptContext* context );
        int compileSection( const std::string& scriptFile, const std::string& text );

        int m_status;

        std::string m_script;
        std::string m_scriptFile;
        std::filesystem::path m_scriptFolder;

        asCJITCompiler* m_jit;
        asIScriptEngine* m_aEngine;
        asIScriptModule* m_asModule;
        asIScriptContext* m_context;

        asDebugger* m_debugger;
};
