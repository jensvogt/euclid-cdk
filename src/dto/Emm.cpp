// SPDX-License-Identifier: Apache-2.0

// Euclid includes
#include <euclid/cdk/dto/Emm.h>

namespace Euclid::CDK::EMM {

    ModuleInstance ToModuleInstance(const boost::json::value &value) {
        return {
                .instanceId = Json::Text(value, "instanceId"),
                .pid = Json::Number(value, "pid"),
                .host = Json::Text(value, "host"),
                .state = Json::Text(value, "state"),
                .socketPath = Json::Text(value, "socketPath"),
                .httpPort = Json::Number(value, "httpPort"),
                .restartCount = Json::Number(value, "restartCount"),
                // -1 is "never reported", which is not the same as reporting nothing - so the
                // default has to be -1 rather than 0, or a server that omitted the field would be
                // read as an instance reporting itself idle.
                .utilisation = Json::Number(value, "utilisation", -1),
                .backlog = Json::Number(value, "backlog", -1),
                .loadReportedAt = Json::Text(value, "loadReportedAt"),
                .backgroundTasks = Json::Number(value, "backgroundTasks"),
                .started = Json::Text(value, "started"),
                .created = Json::Text(value, "created"),
                .modified = Json::Text(value, "modified"),
        };
    }

    Module ToModule(const boost::json::value &value) {

        Module module{
                .name = Json::Text(value, "name"),
                .executable = Json::Text(value, "executable"),
                .socketPath = Json::Text(value, "socketPath"),
                .active = Json::Flag(value, "active"),
                .core = Json::Flag(value, "core"),
                .desiredStopped = Json::Flag(value, "desiredStopped"),
                .autoRestart = Json::Flag(value, "autoRestart"),
                .maxRestarts = Json::Number(value, "maxRestarts"),
                .minInstances = Json::Number(value, "minInstances"),
                .maxInstances = Json::Number(value, "maxInstances"),
                // -1 is "nothing pending" here, the same as the server writes.
                .desiredMinInstances = Json::Number(value, "desiredMinInstances", -1),
                .desiredMaxInstances = Json::Number(value, "desiredMaxInstances", -1),
                .desiredThreads = Json::Number(value, "desiredThreads", -1),
                .logLevel = Json::Text(value, "logLevel"),
                .created = Json::Text(value, "created"),
                .modified = Json::Text(value, "modified"),
                // Sent as null rather than omitted for a module that has never started, which
                // Json::Text reads as empty either way.
                .lastStartTime = Json::Text(value, "lastStartTime"),
                .instances = {},
        };

        for (const auto &document: Json::Documents(value, "instances")) {
            module.instances.push_back(ToModuleInstance(document));
        }
        return module;
    }

    ModulesResult ToModulesResult(const boost::json::value &value) {

        ModulesResult result{.modules = {}, .total = Json::Number(value, "total")};
        for (const auto &document: Json::Documents(value, "modules")) {
            result.modules.push_back(ToModule(document));
        }
        return result;
    }

    InstanceLimits ToInstanceLimits(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .minInstances = Json::Number(value, "minInstances"),
                .maxInstances = Json::Number(value, "maxInstances"),
        };
    }

    ThreadCount ToThreadCount(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .threads = Json::Number(value, "threads"),
                .runningInstances = Json::Number(value, "runningInstances"),
        };
    }

    ModuleLogLevel ToModuleLogLevel(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .logLevel = Json::Text(value, "logLevel"),
                .channel = Json::Text(value, "channel"),
        };
    }

    InstanceSettings ToInstanceSettings(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .minInstances = Json::Number(value, "minInstances"),
                .maxInstances = Json::Number(value, "maxInstances"),
                .minInstancesSource = Json::Text(value, "minInstancesSource"),
                .maxInstancesSource = Json::Text(value, "maxInstancesSource"),
                .runningInstances = Json::Number(value, "runningInstances"),
        };
    }

    ThreadSettings ToThreadSettings(const boost::json::value &value) {

        ThreadSettings settings{
                .name = Json::Text(value, "name"),
                .threads = std::nullopt,
                .source = Json::Text(value, "source"),
                .runningInstances = Json::Number(value, "runningInstances"),
        };
        // Null is an answer here - "the module's own default, which is not knowable from outside" -
        // and must not read as a pool of no threads.
        if (Json::Child(value, "threads").is_number()) settings.threads = Json::Number(value, "threads");
        return settings;
    }

    LogLevelSettings ToLogLevelSettings(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .logLevel = Json::Text(value, "logLevel"),
                .effectiveLevel = Json::Text(value, "effectiveLevel"),
                .source = Json::Text(value, "source"),
                .channel = Json::Text(value, "channel"),
        };
    }

    Backup ToBackup(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .path = Json::Text(value, "path"),
                .accountId = Json::Text(value, "accountId"),
                // "namespace" on the wire, as in EAP, ETS, EAG and EAD.
                .nameSpace = Json::Text(value, "namespace"),
                .startedAt = Json::Text(value, "startedAt"),
                .modified = Json::Text(value, "modified"),
                .size = Json::Number(value, "size"),
                .complete = Json::Flag(value, "complete"),
        };
    }

    BackupsResult ToBackupsResult(const boost::json::value &value) {

        BackupsResult result{
                .directory = Json::Text(value, "directory"),
                // Defaulted true, which is what the server's own default is: a server that said
                // nothing is one where the schedule runs.
                .enabled = Json::Flag(value, "enabled", true),
                .schedule = Json::Text(value, "schedule"),
                .keep = Json::Number(value, "keep"),
                .full = Json::Flag(value, "full"),
                .encrypted = Json::Flag(value, "encrypted"),
                .backups = {},
        };

        for (const auto &document: Json::Documents(value, "backups")) {
            result.backups.push_back(ToBackup(document));
        }
        return result;
    }

    BackupStarted ToBackupStarted(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .directory = Json::Text(value, "directory"),
                .startedAt = Json::Text(value, "startedAt"),
                .full = Json::Flag(value, "full"),
                .encrypted = Json::Flag(value, "encrypted"),
        };
    }

    ModuleStateResult ToModuleStateResult(const boost::json::value &value) {
        return {
                .name = Json::Text(value, "name"),
                .stopped = Json::Flag(value, "stopped"),
                .runningInstances = Json::Number(value, "runningInstances"),
        };
    }

}// namespace Euclid::CDK::EMM
