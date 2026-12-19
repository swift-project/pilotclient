// SPDX-FileCopyrightText: Copyright (C) 2015 swift Project Community / Contributors
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-swift-pilot-client-1

//! \file

#ifndef SWIFT_MISC_SIMULATION_IAIRCRAFTMODELLOADER_H
#define SWIFT_MISC_SIMULATION_IAIRCRAFTMODELLOADER_H

#include <atomic>
#include <functional>
#include <memory>

#include <QDateTime>
#include <QFlags>
#include <QMetaType>
#include <QObject>
#include <QString>
#include <QStringList>

#include "misc/simulation/aircraftmodelinterfaces.h"
#include "misc/simulation/aircraftmodellist.h"
#include "misc/simulation/data/modelcaches.h"
#include "misc/simulation/settings/simulatorsettings.h"
#include "misc/simulation/simulatorinfo.h"
#include "misc/statusmessagelist.h"
#include "misc/swiftmiscexport.h"

namespace swift::misc::simulation
{
    /*!
     * Load the aircraft for a simulator
     * \remark all model loaders share the same model caches of Data::CCentralMultiSimulatorModelCachesProvider
     */
    class SWIFT_MISC_EXPORT IAircraftModelLoader :
        public QObject,
        public data::CCentralMultiSimulatorModelCachesAware,
        public IModelsSetable,
        public IModelsUpdatable
    {
        Q_OBJECT
        Q_INTERFACES(swift::misc::simulation::IModelsSetable)
        Q_INTERFACES(swift::misc::simulation::IModelsUpdatable)
        Q_INTERFACES(swift::misc::simulation::IModelsForSimulatorSetable)
        Q_INTERFACES(swift::misc::simulation::IModelsForSimulatorUpdatable)

    public:
        //! Log categories
        static const QStringList &getLogCategories();

        //! Parser mode
        enum LoadModeFlag
        {
            NotSet = 0,
            LoadDirectly = 1 << 0, //!< load synchronously (blocking), normally for testing
            LoadInBackground = 1 << 1, //!< load in background, asyncronously
            CacheFirst = 1 << 2, //!< always use cache (if it has data)
            CacheSkipped = 1 << 3, //!< ignore cache
            CacheOnly = 1 << 4, //!< only read cache, never load from disk
            InBackgroundWithCache = LoadInBackground | CacheFirst, //!< Background, cached
            InBackgroundNoCache = LoadInBackground | CacheSkipped //!< Background, not checking cache
        };
        Q_DECLARE_FLAGS(LoadMode, LoadModeFlag)

        //! Load mode
        enum LoadFinishedInfo
        {
            CacheLoaded, //!< cache was loaded
            ParsedData, //!< parsed data
            LoadingSkipped, //!< loading skipped (empty directory)
            LoadingFailed //!< loading failed
        };

        //! Loaded info
        static bool isLoadedInfo(LoadFinishedInfo info) { return info == CacheLoaded || info == ParsedData; }

        //! Enum as string
        static const QString &enumToString(LoadFinishedInfo info);

        //! Enum as string
        static const QString &enumToString(LoadModeFlag modeFlag);

        //! Enum as string
        static QString enumToString(LoadMode mode);

        //! Is that mode needing caches synchronized?
        static bool needsCacheSynchronized(LoadMode mode);

        //! Callback to consolidate data, normally with DB data
        //! \remark this has to be a abstarct, as DB handling is subject of swift::core
        using ModelConsolidationCallback = std::function<int(swift::misc::simulation::CAircraftModelList &, bool)>;

        //! Destructor
        ~IAircraftModelLoader() override = default;

        //! Loading finished?
        virtual bool isLoadingFinished() const = 0;

        //! Start the loading process from disk.
        //! Optional DB models can be passed and used for data consolidation.
        void startLoading(LoadMode mode = InBackgroundWithCache,
                          const ModelConsolidationCallback &modelConsolidation = {},
                          const QStringList &modelDirectories = {});

        //! Loading in progress
        //! \threadsafe
        bool isLoadingInProgress() const { return m_loadingInProgress; }

        //! Model directories
        QStringList getModelDirectoriesOrDefault() const;

        //! First directory, can be used when only 1 directory is expected
        QString getFirstModelDirectoryOrDefault() const;

        //! Exclude directories
        QStringList getModelExcludeDirectoryPatterns() const;

        //! Simulator
        const CSimulatorInfo &getSimulator() const { return m_simulator; }

        //! Supported simulator
        bool supportsSimulator(const CSimulatorInfo &simulator) const { return m_simulator == simulator; }

        // Interface implementations
        void setModels(const CAircraftModelList &models) override;
        int updateModels(const CAircraftModelList &models) override;

        //! The simulator has delivered the models requested by simulatorModelsRequested, finishes loading
        //! \remark the models arrive via the context signals, call from the thread of the loader
        void simulatorModelsReceived(const CAircraftModelList &models);

        //! The simulator could not fulfil the models request (e.g. not connected), finishes loading with failure
        //! \remark call from the thread of the loader
        void simulatorModelsRequestFailed(const swift::misc::CStatusMessage &message);

    signals:
        //! Disk loading started
        //! \remark will only indicate loading from disk, not cache loading
        void diskLoadingStarted(const CSimulatorInfo &simulator, IAircraftModelLoader::LoadMode loadMode);

        //! Parsing is finished or cache has been loaded
        //! \remark does to fire if the cache has been changed elsewhere and it has just been reloaded here!
        void loadingFinished(const CStatusMessageList &status, const CSimulatorInfo &simulator,
                             IAircraftModelLoader::LoadFinishedInfo info);

        //! Loading progress, normally from disk
        //! \param simulator corresponding simulator
        //! \param message a progress message which can be sent by each individual loader implementation as needed
        //! \param progressPercentage 0-100 or -1 if not available
        void loadingProgress(const CSimulatorInfo &simulator, const QString &message, int progressPercentage);

        //! Relayed from centralized caches
        //! \remark this can result from loading, the cache changed elsewhere or clearing data
        void cacheChanged(const CSimulatorInfo &simulator);

        //! The installed models are requested from the simulator.
        //! \remark the simulator answers via simulatorModelsReceived (its models travel as context signal), or
        //! simulatorModelsRequestFailed. Core answers the request by triggering the simulator
        //! (ISimulator::triggerModelLoading). The signal is simulator agnostic.
        void simulatorModelsRequested(const CSimulatorInfo &simulator);

    protected:
        //! Constructor
        IAircraftModelLoader(const CSimulatorInfo &simulator, QObject *parent = nullptr);

        //! Start the loading process from disk
        virtual void startLoadingFromDisk(LoadMode mode, const ModelConsolidationCallback &modelConsolidation,
                                          const QStringList &modelDirectories) = 0;

        //! Request the models from the simulator, see simulatorModelsRequested
        //! \remark the consolidation is applied to the models received from the simulator
        void requestModelsFromSimulator(const ModelConsolidationCallback &modelConsolidation);

        //! Get model directories from settings if empty, otherwise checked and UNC path fixed
        QStringList getInitializedModelDirectories(const QStringList &modelDirectories,
                                                   const CSimulatorInfo &simulator) const;

        //! Any cached data?
        bool hasCachedData() const;

        const CSimulatorInfo m_simulator; //!< related simulator
        std::atomic<bool> m_loadingInProgress { false }; //!< loading in progress
        std::atomic<bool> m_cancelLoading { false }; //!< flag, requesting to cancel loading
        std::atomic<bool> m_skipLoadingEmptyModelDir {
            true
        }; //!< loading empty model dirs might erase the cache, so normally we skip it
        CStatusMessageList m_loadingMessages; //!< loading messages
        settings::CMultiSimulatorSettings m_settings { this }; //!< settings

    private:
        //! Descriptive name for loader
        void setObjectInfo(const CSimulatorInfo &simulatorInfo);

        //! Loading completed
        void onLoadingFinished(const CStatusMessageList &statusMsgs, const CSimulatorInfo &simulator,
                               LoadFinishedInfo info);

        //! Cache has been changed
        void onCacheChanged(const CSimulatorInfo &simulator);

        std::atomic<bool> m_awaitingSimulatorModels { false }; //!< models requested from simulator, not yet received
        ModelConsolidationCallback m_simulatorModelConsolidation; //!< consolidation for models from simulator
    };

    /*!
     * Dummy loader for testing
     */
    class SWIFT_MISC_EXPORT CDummyModelLoader : public IAircraftModelLoader
    {
        Q_OBJECT

    public:
        //! Dummy loader
        CDummyModelLoader(const CSimulatorInfo &simulator, QObject *parent);

        //! IAircraftModelLoader::isLoadingFinished
        bool isLoadingFinished() const override;

    protected:
        //! IAircraftModelLoader::startLoadingFromDisk
        void startLoadingFromDisk(LoadMode mode, const ModelConsolidationCallback &modelConsolidation,
                                  const QStringList &modelDirectories) override;

    private:
        qint64 m_loadingStartedTs = -1;
    };
} // namespace swift::misc::simulation

Q_DECLARE_METATYPE(swift::misc::simulation::IAircraftModelLoader::LoadMode)
Q_DECLARE_METATYPE(swift::misc::simulation::IAircraftModelLoader::LoadModeFlag)
Q_DECLARE_METATYPE(swift::misc::simulation::IAircraftModelLoader::LoadFinishedInfo)
Q_DECLARE_OPERATORS_FOR_FLAGS(swift::misc::simulation::IAircraftModelLoader::LoadMode)

#endif // SWIFT_MISC_SIMULATION_IAIRCRAFTMODELLOADER_H
