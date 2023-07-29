/************************************************************************

    main.cpp

    ld-efm-demodulate - LDS sample to EFM data processing
    Copyright (C) 2019 Simon Inns

    This file is part of ld-decode-tools.

    ld-efm-demodulate is free software: you can redistribute it and/or
    modify it under the terms of the GNU General Public License as
    published by the Free Software Foundation, either version 3 of the
    License, or (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.

************************************************************************/

#include <QCoreApplication>
#include <QDebug>
#include <QtGlobal>
#include <QCommandLineParser>

#include "logging.h"

#include "ldsprocess.h"

int main(int argc, char *argv[])
{
    // Set binary mode for stdin and stdout on Windows
    setBinaryMode();

    // Install the local debug message handler
    qInstallMessageHandler(debugOutputHandler);

    QCoreApplication a(argc, argv);

    // Set application name and version
    QCoreApplication::setApplicationName("ld-efm-demodulate");
    QCoreApplication::setApplicationVersion(QString("Branch: %1 / Commit: %2").arg(APP_BRANCH, APP_COMMIT));
    QCoreApplication::setOrganizationDomain("domesday86.com");

    // Set up the command line parser
    QCommandLineParser parser;
    parser.setApplicationDescription(
                "ld-efm-demodulate - LDS sample to EFM data processing\n"
                "\n"
                "(c)2019-2022 Simon Inns\n"
                "GPLv3 Open-Source - github: https://github.com/happycube/ld-decode");
    parser.addHelpOption();
    parser.addVersionOption();

    // -- Options --

    // Add the standard debug options --debug and --quiet
    addStandardDebugOptions(parser);

    // Option to specify sample rate
    QCommandLineOption sampleRateOption(QStringList() << "f" << "sample-rate",
                                        QCoreApplication::translate("main", "Input sample rate in Hz (default 40 MHz)"),
                                        QCoreApplication::translate("main", "freq"));
    parser.addOption(sampleRateOption);

    // -- Positional arguments --

    // Positional argument to specify output data file
    parser.addPositionalArgument("output", QCoreApplication::translate("main", "Specify output EFM data file"));

    // Process the command line options and arguments given by the user
    parser.process(a);

    // Standard logging options
    processStandardDebugOptions(parser);

    // Get the options from the parser
    double sampleRate = 40e6;
    if (parser.isSet(sampleRateOption)) {
        sampleRate = parser.value(sampleRateOption).toDouble();
        if (sampleRate <= 0.0) {
            qCritical("Sample rate must be positive");
            return -1;
        }
    }

    // Get the arguments from the parser
    QString outputFilename;
    QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.count() == 1) {
        outputFilename = positionalArguments.at(0);
    } else {
        // Quit with error
        qCritical("You must specify an output EFM file");
        return -1;
    }

    // Perform the processing
    LdsProcess ldsProcess(sampleRate);
    ldsProcess.process(outputFilename);

    // Quit with success
    return 0;
}
