/*
  DMX Total Control
  testnetplugin.h

  Copyright (c) DMX Total Control contributors

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
*/

#ifndef TESTNETPLUGIN_H
#define TESTNETPLUGIN_H

#include <QStringList>

#include "qlcioplugin.h"

/**
 * A network plugin for the tests (like the Art-Net, E1.31 and OSC ones),
 * without any socket: its lines (inputs and outputs) are the names in its
 * dynamic property "lines" (a QStringList, by default only "127.0.0.1"),
 * and it says, as those plugins, that its lines keep their numbers
 * ("keepsOpenLines"). Other dynamic properties:
 *   "uids"    a QStringList: the UID of each line (default: none)
 *   "busy"    a QStringList: the names of lines that don't open
 *   "nodes"   what nodes() gives of every line, as the Art-Net plugin does
 *   "inputAge" what inputAge() gives, as the Art-Net and E1.31 ones do (-1)
 *   "listed"  an int: how many times its lines were listed (outputs(),
 *             inputs(), and their UIDs)
 *   "sent"    a QStringList, newest last, of what it got:
 *     "open <line> <universe>" / "close <line> <universe>"     an output
 *     "openin <line> <universe>" / "closein <line> <universe>" an input
 *     "feedback <line> <channel> <value>"
 *     "osc <universe> <line> <value> <path>"                   a feedback with an OSC path
 *                                                              (its parameter, a string: what
 *                                                              the OSC plugin sends, to the port
 *                                                              of the universe)
 *     "param <line> <name>=<value>"                            an output parameter
 *     "paramin <line> <name>=<value>"                          an input parameter
 *
 * (w6osc) Built twice: "Test Net", and "Test OSC" (DTC_TEST_OSC, folder
 * testosc/): an OSC device to the mappings, whose kind comes from the name of
 * the plugin, so that no test loads the real OSC plugin and its sockets.
 */
class TestNetPlugin final : public QLCIOPlugin
{
    Q_OBJECT
    Q_INTERFACES(QLCIOPlugin)
    Q_PLUGIN_METADATA(IID QLCIOPlugin_iid)

public:
    void init() override;
    QString name() const override;
    int capabilities() const override;
    QString pluginInfo() const override;

    bool openOutput(quint32 output, quint32 universe) override;
    void closeOutput(quint32 output, quint32 universe) override;
    QStringList outputs() override;
    QStringList outputsUID() override;
    void writeUniverse(quint32 universe, quint32 output, const QByteArray &data, bool dataChanged) override;

    bool openInput(quint32 input, quint32 universe) override;
    void closeInput(quint32 input, quint32 universe) override;
    QStringList inputs() override;
    QStringList inputsUID() override;

    void sendFeedBack(quint32 universe, quint32 output, quint32 channel, uchar value,
                      const QVariant &params) override;
    void setParameter(quint32 universe, quint32 line, Capability type,
                      QString name, QVariant value) override;
    Q_INVOKABLE QVariantList nodes(uint line) const;
    Q_INVOKABLE int inputAge(uint line, uint universe) const;

private:
    QStringList lines() const;
    QStringList uids() const;
    bool opens(quint32 line) const;
    void counted();
    void note(const QString &what);
};

#endif
