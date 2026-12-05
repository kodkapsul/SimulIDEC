/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include "zener.h"
#include "itemlibrary.h"

#include "stringprop.h"

#define tr(str) simulideTr("Zener",str)

Component* Zener::construct( QString type, QString id )
{ return new Zener( type, id ); }

LibraryItem* Zener::libraryItem()
{
    return new LibraryItem(
        tr("Zener Diode"),
        "Rectifiers",
        "zener.png",
        "Zener",
        Zener::construct);
}

Zener::Zener( QString type, QString id )
     : Diode( type, id, true )
{
    remProperty("Model");
    QStringList modelNames;
    for( const auto& model : m_zeners )
        modelNames.append( QString::fromStdString( model.first ) );
    modelNames.sort();

    addProperty( tr("Main"),
        new StrProp<Zener>("Model", tr("Model"), modelNames.join(",")
                           , this, &Zener::propertyModel, &Zener::setPropertyModel, 0,"enum" ) );
}
Zener::~Zener(){}
