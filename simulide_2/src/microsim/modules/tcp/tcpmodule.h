/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <map>
#include <string>

#include "e-element.h"
#include "updatable.h"
#include "transmodule.h"

class QTcpSocket;

class TcpModule : public eElement, public Updatable, public TransModule
{
    public:
        TcpModule( std::string name );
        ~TcpModule();

        enum tcpAction_t{
            tcpNone =0,
            tcpConnect,
            tcpClose,
        };

        struct tcpConnection_t{
            QTcpSocket* socket;
            QString     host;
            int         port;
            int         number;
            tcpAction_t action;
            QByteArray  toSend;
        };

        virtual void initialize() override;
        virtual void updateStep() override;

        void connectTo( int link, QString host, int port );
        void sendMsg( QString msg, int link );
        void closeSocket( int link );

        bool debug() { return m_debug; }
        void setDebug( bool d) { m_debug = d; }

        virtual void tcpConnected( int link );
        virtual void tcpDisconnected( int link );
        virtual void received( QString msg, int link ){;}

    protected:
        void tcpReadyRead( int link );

        bool m_debug;

        std::map<int, tcpConnection_t*> m_tcpConnections;
};
