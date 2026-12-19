// SPDX-FileCopyrightText: Copyright (C) swift Project Community / Contributors
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-swift-pilot-client-1

#ifndef SWIFT_MISC_SIMULATION_MSFS2024_AIRCRAFTMODELLOADERMSFS2024_H
#define SWIFT_MISC_SIMULATION_MSFS2024_AIRCRAFTMODELLOADERMSFS2024_H

#include "misc/simulation/aircraftmodelloader.h"

namespace swift::misc::simulation::msfs2024
{
    //! Msfs2024 aircraft model loader
    //! \remark the models are not read from disk, the loader requests them from the simulator. The simulator delivers
    //! them via context signal, which finishes the loading (see IAircraftModelLoader::simulatorModelsRequested)
    class CAircraftModelLoaderMsfs2024 : public IAircraftModelLoader
    {
        Q_OBJECT

    public:
        //! Constructor
        CAircraftModelLoaderMsfs2024(QObject *parent = nullptr);

        //! \copydoc IAircraftModelLoader::isLoadingFinished
        bool isLoadingFinished() const override;

    protected:
        //! \copydoc IAircraftModelLoader::startLoadingFromDisk
        //! \remark requests the models from the simulator, loading finishes asynchronously
        void startLoadingFromDisk(LoadMode mode, const ModelConsolidationCallback &modelConsolidation,
                                  const QStringList &modelDirectories) override;
    };

} // namespace swift::misc::simulation::msfs2024

#endif // SWIFT_MISC_SIMULATION_MSFS2024_AIRCRAFTMODELLOADERMSFS2024_H
