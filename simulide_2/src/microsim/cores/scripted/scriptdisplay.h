/***************************************************************************
 *   Copyright (C) 2023 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <string>
#include <vector>

#include "scriptperif.h"
#include "display.h"

class asIScriptFunction;
class CScriptArray;

class ScriptDisplay : public DisplayArea, public ScriptPerif
{
    public:
        ScriptDisplay( int width, int height, const std::string& name );
        ~ScriptDisplay();

        virtual void initialize() override;

        virtual std::vector<std::string> registerScript( ScriptCpu* cpu ) override;
        virtual void startScript() override;

        void setData( CScriptArray* d );
        void setPalette( CScriptArray* p );

    private:

        asIScriptFunction* m_clear;

        std::vector<int> m_palette;

        static bool registerScriptMethods( asIScriptEngine* engine );
};
