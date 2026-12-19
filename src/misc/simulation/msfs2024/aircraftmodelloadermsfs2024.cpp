// SPDX-FileCopyrightText: Copyright (C) swift Project Community / Contributors
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-swift-pilot-client-1

#include "misc/simulation/msfs2024/aircraftmodelloadermsfs2024.h"

using namespace swift::misc;
using namespace swift::misc::simulation;

namespace swift::misc::simulation::msfs2024
{
    CAircraftModelLoaderMsfs2024::CAircraftModelLoaderMsfs2024(QObject *parent)
        : simulation::IAircraftModelLoader(simulation::CSimulatorInfo::msfs2024(), parent)
    {
        // no model directories for MSFS2024, the simulator provides the models
        m_skipLoadingEmptyModelDir = false;
    }

    bool CAircraftModelLoaderMsfs2024::isLoadingFinished() const { return !this->isLoadingInProgress(); }

    void CAircraftModelLoaderMsfs2024::startLoadingFromDisk(IAircraftModelLoader::LoadMode mode,
                                                            const IAircraftModelLoader::ModelConsolidationCallback &modelConsolidation,
                                                            const QStringList &modelDirectories)
    {
        Q_UNUSED(modelDirectories)
        emit this->diskLoadingStarted(m_simulator, mode);
        this->requestModelsFromSimulator(modelConsolidation);
    }

} // namespace swift::misc::simulation::msfs2024
