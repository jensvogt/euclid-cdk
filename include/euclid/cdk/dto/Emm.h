// SPDX-License-Identifier: Apache-2.0

#pragma once

// C++ includes
#include <optional>
#include <string>
#include <vector>

// Boost includes
#include <boost/json.hpp>

// Euclid includes
#include <euclid/cdk/Export.h>
#include <euclid/cdk/Json.h>

/**
 * @file
 * @brief The shapes EMM sends back, and the readers that parse them.
 */

namespace Euclid::CDK::EMM {

    /**
     * @brief One running process of a module, as the manager records it.
     */
    struct EUCLID_CDK_API ModuleInstance {
        std::string instanceId;
        long pid{};

        /**
         * @brief Which machine that pid is on. Empty on a single-host installation, where it says
         * nothing anybody did not already know, and on a record written before the field existed.
         */
        std::string host;
        std::string state;
        std::string socketPath;

        /**
         * @brief The port this instance was given for its own HTTP listener, 0 for a module with
         * none.
         *
         * @par
         * For an application pool this is the answer to "where is this one actually serving", and
         * nothing else exposes it.
         */
        long httpPort{};
        long restartCount{};

        /**
         * @brief How loaded the instance says it is, and how much work is waiting.
         *
         * @par
         * Written by the instance about itself - the manager never writes these and cannot observe
         * them - and they are the whole of what the autoscaler acts on for an application.
         *
         * @par
         * **-1 means the instance has never reported**, which is a different thing from reporting no
         * load: a module that does not report, an SDK too old to know how, or a call being refused.
         * Zero is a real reading.
         */
        long utilisation{};
        long backlog{};

        /**
         * @brief When it last reported, or empty if it never has.
         */
        std::string loadReportedAt;

        /**
         * @brief Work the instance is doing that no request is waiting on - a background purge, say.
         * Scale-down passes over an instance reporting any.
         */
        long backgroundTasks{};

        /**
         * @brief When the running process started, which is what uptime is counted from; empty when
         * nothing is running. Distinct from created, which belongs to the slot and outlives every
         * process in it.
         */
        std::string started;
        std::string created;
        std::string modified;
    };

    /**
     * @brief One module the manager knows about, and the processes it is running for it.
     *
     * @par
     * "module" here is wider than it sounds: euclid's own services are modules, and so is every
     * application pool EAP runs and every transfer server ETS runs. Module::core is what separates
     * them, and it decides what the control actions will accept.
     */
    struct EUCLID_CDK_API Module {
        std::string name;
        std::string executable;
        std::string socketPath;
        bool active{};

        /**
         * @brief Whether this is one of euclid's own services rather than an application pool or a
         * transfer server.
         *
         * @par
         * Worth reading before asking: only a core module can be started and stopped here, because
         * an application's or a transfer server's desired state belongs to EAP and ETS and anything
         * recorded here would be undone within seconds. Reported so a caller can say so rather than
         * learn it from a refusal.
         */
        bool core{};

        /**
         * @brief Whether somebody has asked for this module to stay stopped.
         */
        bool desiredStopped{};
        bool autoRestart{};
        long maxRestarts{};
        long minInstances{};
        long maxInstances{};

        /**
         * @brief Limits asked for but not yet reconciled into the three above; -1 for nothing
         * pending.
         *
         * @par
         * Without these, a caller adjusting a limit twice in quick succession would compute the
         * second change from the value the first one has already replaced.
         */
        long desiredMinInstances{};
        long desiredMaxInstances{};
        long desiredThreads{};

        /**
         * @brief The level this module logs at, or empty when it is under the configured default.
         */
        std::string logLevel;
        std::string created;
        std::string modified;

        /**
         * @brief When the module was last started, or empty if never.
         */
        std::string lastStartTime;
        std::vector<ModuleInstance> instances;
    };

    /**
     * @brief Every module the manager knows about.
     */
    struct EUCLID_CDK_API ModulesResult {
        std::vector<Module> modules;
        long total{};
    };

    /**
     * @brief What a change to a module's instance limits came to.
     *
     * @par
     * The figures are what will stand once the manager reconciles, which is the pair the next change
     * should be computed from.
     */
    struct EUCLID_CDK_API InstanceLimits {
        std::string name;
        long minInstances{};
        long maxInstances{};
    };

    /**
     * @brief What a change to a module's worker-thread count came to.
     */
    struct EUCLID_CDK_API ThreadCount {
        std::string name;
        long threads{};

        /**
         * @brief How many instances the manager still has to cycle through before every one of them
         * runs with the new count - a thread count is fixed when a process starts.
         */
        long runningInstances{};
    };

    /**
     * @brief What a module logs at now, and the channel it logs on.
     *
     * @par
     * An empty logLevel means the level was taken back rather than changed: the module is under
     * whatever the installation's logging configuration says again.
     */
    struct EUCLID_CDK_API ModuleLogLevel {
        std::string name;
        std::string logLevel;
        std::string channel;
    };

    /**
     * @brief The instance limits in force for one module, and where each came from.
     */
    struct EUCLID_CDK_API InstanceSettings {
        std::string name;
        long minInstances{};
        long maxInstances{};

        /**
         * @brief SourceSetInstances when it was asked for at runtime, SourceConfiguration otherwise.
         */
        std::string minInstancesSource;
        std::string maxInstancesSource;

        /**
         * @brief How many run now, which the manager keeps within the limits.
         */
        long runningInstances{};
    };

    /**
     * @brief How many worker threads a module's processes run, and what decided it.
     */
    struct EUCLID_CDK_API ThreadSettings {
        std::string name;

        /**
         * @brief The count, or unset when neither SetThreads() nor the configuration says anything:
         * the default is then compiled into the module, and the server says so rather than guess.
         */
        std::optional<long> threads;

        /**
         * @brief SourceSetThreads, SourceConfiguration or SourceModuleDefault.
         */
        std::string source;

        /**
         * @brief How many instances run now. One started before the last SetThreads() keeps the old
         * count until the manager has cycled it.
         */
        long runningInstances{};
    };

    /**
     * @brief What a module logs at, and what decided it.
     */
    struct EUCLID_CDK_API LogLevelSettings {
        std::string name;

        /**
         * @brief What SetLogLevel() recorded, or empty when nothing is.
         */
        std::string logLevel;

        /**
         * @brief The level its output is passed on at, whoever set it.
         */
        std::string effectiveLevel;

        /**
         * @brief SourceSetLogLevel or SourceConfiguration.
         */
        std::string source;
        std::string channel;
    };

    /**
     * @brief What a start, stop or restart was recorded as.
     *
     * @par
     * None of the three waits: the manager acts on its next reconcile, so "runningInstances" is the
     * pool as it was when the request was answered rather than as it will be.
     */
    struct EUCLID_CDK_API ModuleStateResult {
        std::string name;

        /**
         * @brief What the module's desired state now is. Always false from RestartModule(), which
         * changes no desired state.
         */
        bool stopped{};
        long runningInstances{};
    };

    /**
     * @brief One backup archive on disk.
     *
     * @par
     * A backup is written per scope: one at the top, one per account, one per namespace, all under
     * the same file name. "accountId" and "namespace" say which scope this file holds - both empty
     * for the top one, the namespace empty for an account's own.
     */
    struct EUCLID_CDK_API Backup {
        std::string name;
        std::string path;
        std::string accountId;
        std::string nameSpace;

        /**
         * @brief When the backup this file belongs to began, taken from its name - which is what
         * groups the files of one run across the scopes.
         */
        std::string startedAt;
        std::string modified;
        long size{};

        /**
         * @brief Whether the archive was finished.
         *
         * @par
         * False is a backup that was still being written when the process went down. Nothing waits
         * for a backup, so the payload is left where it is and shows up here rather than being
         * cleaned away - which is what makes an interrupted run visible instead of silently absent.
         */
        bool complete{};
    };

    /**
     * @brief The backups on disk, and the schedule that writes them.
     */
    struct EUCLID_CDK_API BackupsResult {
        std::string directory;

        /**
         * @brief Whether the scheduled backup runs at all.
         */
        bool enabled{};

        /**
         * @brief The cron expression it runs on.
         */
        std::string schedule;

        /**
         * @brief How many archives are kept before the oldest is dropped.
         */
        long keep{};

        /**
         * @brief What the *next* backup will take, which is not necessarily what the configuration
         * asks for: a full backup is dropped when a passphrase is set.
         */
        bool full{};

        /**
         * @brief Whether a passphrase is configured, and so whether the archives are sealed.
         */
        bool encrypted{};
        std::vector<Backup> backups;
    };

    /**
     * @brief A backup that has been started.
     *
     * @par
     * Answered with HTTP 202 rather than 200, and the distinction is the point: the archive named
     * here does not exist yet. Nothing waits for a backup, so this says what was started and
     * Emm::ListBackups() is where it is found once it is done.
     */
    struct EUCLID_CDK_API BackupStarted {
        std::string name;
        std::string directory;
        std::string startedAt;
        bool full{};
        bool encrypted{};
    };

    /**
     * @brief Reads one instance of a module.
     */
    [[nodiscard]]
    EUCLID_CDK_API ModuleInstance ToModuleInstance(const boost::json::value &value);

    /**
     * @brief Reads a module.
     */
    [[nodiscard]]
    EUCLID_CDK_API Module ToModule(const boost::json::value &value);

    /**
     * @brief Reads a list-modules response.
     */
    [[nodiscard]]
    EUCLID_CDK_API ModulesResult ToModulesResult(const boost::json::value &value);

    /**
     * @brief Reads a set-instances response.
     */
    [[nodiscard]]
    EUCLID_CDK_API InstanceLimits ToInstanceLimits(const boost::json::value &value);

    /**
     * @brief Reads a set-threads response.
     */
    [[nodiscard]]
    EUCLID_CDK_API ThreadCount ToThreadCount(const boost::json::value &value);

    /**
     * @brief Reads a set-log-level response.
     */
    [[nodiscard]]
    EUCLID_CDK_API ModuleLogLevel ToModuleLogLevel(const boost::json::value &value);

    /**
     * @brief Reads one backup archive.
     */
    [[nodiscard]]
    EUCLID_CDK_API Backup ToBackup(const boost::json::value &value);

    /**
     * @brief Reads a list-backups response.
     */
    [[nodiscard]]
    EUCLID_CDK_API BackupsResult ToBackupsResult(const boost::json::value &value);

    /**
     * @brief Reads a create-backup response.
     */
    [[nodiscard]]
    EUCLID_CDK_API BackupStarted ToBackupStarted(const boost::json::value &value);

    /**
     * @brief Reads a start-module, stop-module or restart-module response.
     */
    [[nodiscard]]
    EUCLID_CDK_API ModuleStateResult ToModuleStateResult(const boost::json::value &value);

    /**
     * @brief Reads a get-instances response.
     */
    [[nodiscard]]
    EUCLID_CDK_API InstanceSettings ToInstanceSettings(const boost::json::value &value);

    /**
     * @brief Reads a get-threads response.
     */
    [[nodiscard]]
    EUCLID_CDK_API ThreadSettings ToThreadSettings(const boost::json::value &value);

    /**
     * @brief Reads a get-log-level response.
     */
    [[nodiscard]]
    EUCLID_CDK_API LogLevelSettings ToLogLevelSettings(const boost::json::value &value);

}// namespace Euclid::CDK::EMM
