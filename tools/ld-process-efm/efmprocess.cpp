/************************************************************************

    efmprocess.cpp

    ld-process-efm - EFM data decoder
    Copyright (C) 2019-2022 Simon Inns

    This file is part of ld-decode-tools.

    ld-process-efm is free software: you can redistribute it and/or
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

#include "efmprocess.h"

EfmProcess::EfmProcess(bool debug_efmToF3Frames, bool debug_syncF3Frames,
                       bool debug_f3ToF2Frames, bool debug_f2ToF1Frames,
                       bool debug_f1ToAudio, bool debug_f1ToData,
                       ErrorTreatment errorTreatment,
                       bool padInitialDiscTime, bool _decodeAsData, bool noTimeStamp)
    : decodeAsAudio(!_decodeAsData), decodeAsData(_decodeAsData),
      efmToF3Frames(debug_efmToF3Frames),
      syncF3Frames(debug_syncF3Frames),
      f3ToF2Frames(noTimeStamp, debug_f3ToF2Frames),
      f2ToF1Frames(noTimeStamp, debug_f2ToF1Frames),
      f1ToAudio(padInitialDiscTime, errorTreatment,
                F1ToAudio::ConcealType::linear, debug_f1ToAudio),
      f1ToData(debug_f1ToData)
{
}

// Output the result of the decode to qInfo
void EfmProcess::reportStatistics()
{
    efmToF3Frames.reportStatistics();
    syncF3Frames.reportStatistics();
    f3ToF2Frames.reportStatistics();
    f2ToF1Frames.reportStatistics();
    if (decodeAsAudio) f1ToAudio.reportStatistics();
    if (decodeAsData) f1ToData.reportStatistics();
}

// Process the EFM file
bool EfmProcess::process(QString inputFilename, QString outputFilename)
{
    // Start of file handling
    QFile inputFileHandle;
    QFile outputFileHandle;

    // Ensure input file is valid
    if (inputFilename.isEmpty()) {
        qDebug() << "EfmDecoder::process(): Input EFM filename is empty!";
        return false;
    }
    if (inputFilename == outputFilename) {
        qDebug() << "EfmDecoder::process(): Input and output files cannot be the same!";
        return false;
    }

    // Open the input EFM data file
    inputFileHandle.setFileName(inputFilename);
    if (!inputFileHandle.open(QIODevice::ReadOnly)) {
        // Failed to open file
        qDebug() << "EfmDecoder::process(): Could not open EFM input file";
        return false;
    } else qDebug() << "EfmDecoder::process(): Opened EFM input file:" << inputFilename;

    // Open output file
    outputFileHandle.setFileName(outputFilename);
    if (outputFileHandle.exists()) outputFileHandle.remove();
    if (!outputFileHandle.open(QIODevice::WriteOnly)) {
        // Failed to open file
        qFatal("EfmDecoder::process(): Could not open output file - this is fatal!");
        return false;
    } else qDebug() << "EfmDecoder::process(): Opened output file:" << outputFilename;

    qDebug() << "EfmProcess::process(): Starting EFM processing";

    // Clear EFM decoding statistics
    reset();

    // Variables for processing progress reporting
    qint64 initialInputFileSize = inputFileHandle.bytesAvailable();
    qint32 lastPercent = 0;

    // Set input EFM data buffer size in 256K blocks
    qint32 bufferSize = 1024 * 256;

    while(inputFileHandle.bytesAvailable() > 0) {
        // Get a buffer of EFM data
        QByteArray inputEfmBuffer;
        inputEfmBuffer.resize(bufferSize);

        qint64 bytesRead = inputFileHandle.read(inputEfmBuffer.data(), inputEfmBuffer.size());
        if (bytesRead != bufferSize) inputEfmBuffer.resize(static_cast<qint32>(bytesRead));

        // Perform EFM processing
        QVector<F3Frame> initialF3Frames = efmToF3Frames.process(inputEfmBuffer);
        QVector<F3Frame> syncedF3Frames = syncF3Frames.process(initialF3Frames);
        QVector<F2Frame> f2Frames = f3ToF2Frames.process(syncedF3Frames);
        QVector<F1Frame> f1Frames = f2ToF1Frames.process(f2Frames);

        // Process as either audio or data
        if (decodeAsAudio) {
            outputFileHandle.write(f1ToAudio.process(f1Frames));
        } else {
            outputFileHandle.write(f1ToData.process(f1Frames));
        }

        // Report progress to user
        qreal percent = 100 - (100.0 / static_cast<qreal>(initialInputFileSize)) * static_cast<qreal>(inputFileHandle.bytesAvailable());
        if (static_cast<qint32>(percent) > lastPercent) {
            qInfo().nospace() << "Processed " << static_cast<qint32>(percent) << "%";
        }
        lastPercent = static_cast<qint32>(percent);
    }

    // Check if audio is available
    if (f1ToAudio.getStatistics().totalSamples > 0) qDebug() << "EfmProcess::process(): Audio is available";
    if (f1ToData.getStatistics().totalSectors > 0) qDebug() << "EfmProcess::process(): Data is available";

    // Close all files
    inputFileHandle.close();
    outputFileHandle.close();

    // Report the final decode statistics to qInfo
    reportStatistics();

    // Processing complete
    qDebug() << "EfmProcess::process(): EFM processing complete";
    return true;
}

// Return statistics about the decoding process
EfmProcess::Statistics EfmProcess::getStatistics(void)
{
    // Gather statistics
    statistics.f3ToF2Frames = f3ToF2Frames.getStatistics();
    statistics.syncF3Frames = syncF3Frames.getStatistics();
    statistics.efmToF3Frames = efmToF3Frames.getStatistics();
    statistics.f2ToF1Frames = f2ToF1Frames.getStatistics();
    statistics.f1ToAudio = f1ToAudio.getStatistics();
    statistics.f1ToData = f1ToData.getStatistics();

    return statistics;
}

// Method to reset decoding classes
void EfmProcess::reset()
{
    efmToF3Frames.reset();
    syncF3Frames.reset();
    f3ToF2Frames.reset();
    f2ToF1Frames.reset();
    f1ToAudio.reset();
    f1ToData.reset();
}
