/***************************************************************************
 *   Copyright (C) 2023 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>
#include <vector>

class ScriptCpu;
class asIScriptEngine;

class ScriptPerif
{
    public:
        ScriptPerif( std::string name );
        ~ScriptPerif();

        virtual std::vector<std::string> registerScript( ScriptCpu* cpu ){ return {}; }
        virtual void startScript(){;}

        std::string type() { return m_type; }

    protected:
        std::string m_perifName;

        ScriptCpu* m_scriptCpu;

        std::string m_type;

        std::vector<std::string> m_methods;
};
